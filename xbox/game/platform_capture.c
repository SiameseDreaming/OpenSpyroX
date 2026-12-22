static int slots_measure[4];
#define CAPTURE_MODEL_SLOT_measure(j,k) (slots_measure[j]=(k))
#include "platform_ft4.h"
#include "platform_f4.h"
#include "platform_f3.h"
#include "platform_ft3.h"
/* Live bounded GP0 recorder: only guest CPU data copied by guest worker;
 * NEVER touch pbkit or the Xbox backbuffer from this translation unit.
 * The UI thread reads and resets only at the cooperative VSync park.
 */
#include "platform_capture.h"
#include "../renderer/backdrop.h"
uint32_t strips_pause[512];
#ifdef X_live_SUBPIXEL
#include "precision_precision.h"
#include "../session/depth.inc"
#include "../renderer/flat.inc"
#endif
#include <string.h>
extern int xbox_memory_guest_valid(uint64_t addr,uint64_t bytes);
extern uint8_t *xbox_memory_guest_checked(uint64_t addr,uint64_t bytes);
_Alignas(16) static uint32_t records[X_capture_MAX_RECORDS][X_capture_WORDS];
static X_capture_CaptureStatus status79;
#include "platform_spill.inc"
static uint32_t le32(const uint8_t *p){
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
void xbox_capture_capture_reset(void){
    /* A world may already be projected for the next submission. */
#ifdef X_live_SUBPIXEL
    resetPool_measure();resetGems_sample();
#endif
    x_live_peak_check();
    if(status79.spill_bytes)release_live();
    offset_live=0;
    memset(&status79,0,sizeof(status79));
}
RecordSpan_resident resident_resident(uint32_t n){
    if(!n || offset_live>=status79.count || n>status79.count-offset_live ||
       offset_live>=X_capture_MAX_RECORDS || n>X_capture_MAX_RECORDS-offset_live)return NULL;
    return records+offset_live;
}
const uint32_t *x_live_record(uint32_t index){
    if(offset_live>=status79.count || index>=status79.count-offset_live)return NULL;
    index+=offset_live;
    return index<X_capture_MAX_RECORDS ? records[index] : restore_live(index);
}
void xbox_capture_capture_vblank(void){if(status79.vblanks!=UINT32_MAX)++status79.vblanks;}
void xbox_capture_capture_flush(void){if(status79.flushes!=UINT32_MAX)++status79.flushes;}
X_capture_CaptureStatus xbox_capture_capture_status(void){return status79;}
int xbox_capture_capture_record(uint32_t index,uint32_t out[X_capture_WORDS]){
    const uint32_t *r=x_live_record(index);
    if(!out || !r)return 0;
    memcpy(out,r,X_capture_WORDS*4u);return 1;
}
/* The cooperative worker owns the next inline slot until count advances.
 * Spill records retain a separate temporary wire buffer. */
static inline uint32_t *capture_wire_live(uint32_t fallback[12]){
    return !status79.full && status79.count<X_capture_MAX_RECORDS ?
        records[status79.count]+20 : fallback;
}
void x_live_capture_snapshot(uint32_t guest_addr,uint32_t word_count,
                             const Xbox_state_GpuState *s,uint32_t mask_set,
                             uint32_t mask_check,uint32_t blend_mode,const uint32_t *words){
    if(!s || !words || !word_count || word_count>12){++status79.bad_pointer;return;}
    uint32_t *r;
    uint32_t temp[32];
    if(status79.full || status79.count>=(spill_live?X_live_LIMIT:X_capture_MAX_RECORDS)){
        ++status79.dropped;status79.full=1;return;
    }
    r=status79.count<X_capture_MAX_RECORDS?records[status79.count]:temp;

    r[0]=status79.count;r[1]=status79.vblanks;r[2]=status79.flushes;
    r[3]=guest_addr;r[4]=word_count;r[5]=words[0]>>24;
    r[6]=s->area_x0;r[7]=s->area_y0;r[8]=s->area_x1;r[9]=s->area_y1;
    r[10]=s->offset_x;r[11]=s->offset_y;r[12]=s->texpage_mode;
    r[13]=s->win_x;r[14]=s->win_y;r[15]=s->win_w;r[16]=s->win_h;
    r[17]=mask_set;r[18]=mask_check;r[19]=blend_mode;
    if(words!=r+20)memcpy(r+20,words,word_count*sizeof *r);
    noteStrip_pause(r[0],r+20,word_count);
    /* Expanded packets start from a zero-padded wire, including reused slots. */
    switch(word_count){
    case 6: __builtin_memset(r+26,0,24);break;
    case 8: __builtin_memset(r+28,0,16);break;
    case 9: __builtin_memset(r+29,0,12);break;
    case 12: break;
    default: memset(r+20+word_count,0,(12-word_count)*sizeof *r);
    }
    /* Keep the wire length in guest accounting. Store canonical NV2A records. */
#ifdef X_live_SUBPIXEL
    flat_pause(r,word_count,guest_addr);
#endif
    if(r[5]==0x22u && word_count==4u){
        x_live_expand_f3(r+20);
        r[4]=6u;r[5]=0x32u;
    }
    if(r[5]==0x26u && word_count==7u){
        x_live_expand_ft3(r+20);
        r[4]=9u;
        r[5]=0x36u;
    }
    if(r[5]==0x28u && word_count==5u){
        x_live_expand_f4(r+20);
        r[4]=8u;
        r[5]=0x38u;
    }
    if((r[5]==0x2cu || r[5]==0x2eu) && word_count==9u){
        x_quad_expand_ft4(r+20);
        r[4]=12u;
        r[5]=r[20]>>24;
    }
    if(r==temp && !save_live(r)){++status79.dropped;status79.full=1;return;}
#ifdef X_live_SUBPIXEL
    _Static_assert(PRECISION_SLOTS_live==X_capture_MAX_RECORDS,"precision slot count");
    precision_packet_live(status79.count,guest_addr,r);
    freeze_world(status79.count,r+20,r[5],guest_addr);
#endif
    /* Count only successful canonical records while the opcode is hot. */
    status79.blend_packets+=(r[5]>>1)&1u;
    ++status79.count;
}

void xbox_capture_capture_accepted(uint32_t guest_addr,uint32_t word_count,
                             const Xbox_state_GpuState *s,uint32_t mask_set,
                             uint32_t mask_check,uint32_t blend_mode){
    uint32_t words[12];
    const uint8_t *p;
    if(!s || !word_count || word_count>12u ||
       !xbox_memory_guest_valid((uint64_t)guest_addr,(uint64_t)word_count*4u) ||
       !(p=xbox_memory_guest_checked((uint64_t)guest_addr,(uint64_t)word_count*4u))){
        ++status79.bad_pointer;return;
    }
    for(unsigned i=0;i<word_count;i++)words[i]=le32(p+4u*i);
    x_live_capture_snapshot(guest_addr,word_count,s,mask_set,mask_check,blend_mode,words);
}

uint32_t (*lab_records_bench(unsigned count))[32]{
    if(offset_live || status79.spill_bytes || count>X_capture_MAX_RECORDS)return NULL;
    if(count)status79.count=count;
    return records;
}
