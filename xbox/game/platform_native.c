#include <stdint.h>
#include <string.h>
#include "memory_memory_adapter.h"
#include "timing_gpu_profile.h"
#include "platform_native.h"
static size_t Psyz_CdPullSamples(short *,size_t);
#include "../host-build/spu.inc"
_Static_assert(sizeof(spu)==543940 && sizeof(bank_live)==512,"PsyZ layout changed");
_Static_assert(offsetof(__typeof__(spu),initialized)==543936,"SPU flag offset");
#ifdef X_live_MIX_TEST
X_live_Native x_live_native;
static uint16_t wants[735],returns[735];
static short refill[2*(4096+735)],output[1470];
static unsigned calls,frames,cursor,consumed;
#endif
static uint32_t live_base;
static unsigned empty_live;
uint32_t x_live_empty_skips;
static X_live_Fetch fetch_live;
uint32_t x_live_cd_cycles,x_live_cd_frames,x_live_cd_calls,x_live_cd_error;
#define result x_live_native
static int copy_checked(void *dst,uint64_t addr,unsigned bytes){
    if(!addr || !xbox_memory_guest_valid(addr,bytes))return 0;
    const uint8_t *p=xbox_memory_guest_checked(addr,bytes);
    if(!p)return 0;
    memcpy(dst,p,bytes);
    return 1;
}
static int valid_live(void){
    if(spu.initialized!=1 || spu.cd_ring_read>=4096 || spu.cd_ring_count>4096 ||
       spu.capture_pos>=1024 || (spu.capture_pos&1))return 0;
    for(unsigned i=0;i<24;i++){
        VoiceState *v=&spu.voice[i];
        if(v->cur_addr>=sizeof spu.ram || v->repeat_addr>=sizeof spu.ram ||
           v->gpos>=4 || v->sample_idx>28 || v->spos>=0x60000 ||
           (unsigned)v->env_state>ADSR_OFF || (unsigned)v->env_vol>32767)return 0;

    }
    return 1;
}
/* Bind the actual parked worker's aligned SPU state only for this pull.
 * The output thread has no reference to the guest or to this mixer. */
int x_live_mix_live(uint64_t base,uint64_t slot,uint64_t fresh,short *pcm,X_live_Fetch fetch){
    uint32_t regs;
    if(!pcm || !fetch || base>UINT32_MAX-sizeof spu || !base || (base&3) ||
       !copy_checked(&regs,slot,4) || !regs || (regs&3) ||
       !xbox_memory_guest_valid(base,sizeof spu) || !xbox_memory_guest_valid(regs,sizeof bank_live) ||
       !fresh || !xbox_memory_guest_valid(fresh,4))return -1;
    void *state=xbox_memory_guest_checked(base,sizeof spu);
    void *bank=xbox_memory_guest_checked(regs,sizeof bank_live);
    if(!state || !bank || (((uintptr_t)state|(uintptr_t)bank)&3u))return -1;
    state_live=state;_spu_RXX=bank;
    int ok=0;
    if(spu.initialized){
        if(valid_live()){
            fetch_live=fetch;live_base=(uint32_t)base;
            empty_live=0;
            mix_live(pcm,735);
            fetch_live=NULL;
            memset(xbox_memory_guest_checked(fresh,4),0,4);
            ok=x_live_cd_error?-1:1;
        }else ok=-1;
    }
#ifdef X_live_MIX_TEST
    state_live=&shadow_live;
#else
    state_live=NULL;
#endif
    _spu_RXX=&bank_live;
    return ok;
}
#ifdef X_live_MIX_TEST
void x_live_snapshot(uint64_t state,uint64_t regs){
    uint32_t address;
    result=(X_live_Native){.invalid=1};
    calls=frames=0;
    if(!copy_checked(&spu,state,sizeof spu) ||
       !copy_checked(&address,regs,sizeof address) ||
       !copy_checked(&bank_live,address,sizeof bank_live))return;
    if(!valid_live())return;
    for(unsigned i=0;i<24;i++)result.voices+=!!spu.voice[i].active;
    result.invalid=0;result.ready=1;
}
/* A block can refill at most one ring plus 735 consumed frames.
 * Keep zero-length responses too, so refill timing must agree. */
void x_live_cd_record(uint32_t addr,uint32_t requested,uint32_t got){
    if(!result.ready || result.invalid)return;
    if(calls>=735 || got>requested || requested>4096 || got>4096+735-frames ||
       (got && !copy_checked(refill+2*frames,addr,4*got))){
        result.invalid=2;return;
    }
    wants[calls]=requested;returns[calls++]=got;frames+=got;
}
#else
void x_live_cd_record(uint32_t addr,uint32_t requested,uint32_t got){
    (void)addr;(void)requested;(void)got;
}
#endif
static size_t Psyz_CdPullSamples(short *dst,size_t n){
    if(fetch_live){
        /* A zero refill means idle or EOF. The worker cannot start a new
         * stream inside this synchronous 735-frame mix. Retry next block. */
        if(empty_live){++x_live_empty_skips;return 0;}
        size_t off=(size_t)((uint8_t*)dst-(uint8_t*)state_live);
        if(off>=sizeof spu || n>(sizeof spu-off)/4){x_live_cd_error=1;return 0;}
        uint64_t t=xbox_timing_read_tsc();
        unsigned got=fetch_live(live_base+(uint32_t)off,(uint32_t)n);
        x_live_cd_cycles+=(uint32_t)(xbox_timing_read_tsc()-t);
        ++x_live_cd_calls;
        if(got>n){x_live_cd_error=2;return 0;}
        if(!got)empty_live=1;
        x_live_cd_frames+=got;
        return got;
    }
#ifdef X_live_MIX_TEST
    if(cursor>=calls || wants[cursor]!=n){result.invalid=3;return 0;}
    unsigned got=returns[cursor++];
    if(got>frames-consumed || got>n){result.invalid=3;return 0;}
    if(got)memcpy(dst,refill+2*consumed,4*got);
    consumed+=got;
    return got;
#else
    return 0;
#endif
}
#ifdef X_live_MIX_TEST
void x_live_compare(const uint8_t *pcm){
    if(!result.ready || result.invalid)return;
    cursor=consumed=0;
    uint32_t began=x_live_clock_ms();
    uint64_t start=xbox_timing_read_tsc();
    mix_live(output,735);
    unsigned cost=(uint32_t)(xbox_timing_read_tsc()-start);
    result.wall_ms+=x_live_clock_ms()-began;
    if(result.invalid || cursor!=calls || consumed!=frames){result.invalid=3;return;}
    ++result.blocks;result.cycles+=cost;
    if(cost>result.worst)result.worst=cost;
    result.cd_calls+=calls;result.cd_frames+=frames;
    for(unsigned i=0;i<1470;i++){
        short sample;
        memcpy(&sample,pcm+2*i,2);
        int diff=sample-output[i];
        unsigned delta=diff<0?-diff:diff;
        result.mismatches+=delta!=0;
        if(delta>result.max_error)result.max_error=delta;
    }
    calls=frames=0;
}
#endif
