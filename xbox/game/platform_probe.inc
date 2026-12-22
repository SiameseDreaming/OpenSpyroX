#include "../../build/upstream/include/gamestate.h"
#define TRIAL_live_OWNER
#include "platform_trial.h"
#include "platform_native.h"
#include "platform_ring.h"
uint32_t x_live_clock_ms(void){return GetTickCount();}
int x_live_game_mix(short *pcm);
static int x_live_terminal,x_live_exported,enabled_live;
static Ring_live ring_live;
static unsigned device_live;
static struct {
    uint32_t blocks,invalid,peak,nonzero,wall,started,worst,device_error,cd_us,mix_us;
} audio_live;
/* The callback sees only the last completed frame. Zero means boot. */
static uint32_t context_live,hud_lost_live;
static void audio_context_live(unsigned state,unsigned level,unsigned frame){
    __atomic_store_n(&context_live,(frame<<14)|((level&255u)<<6)|(state&63u),__ATOMIC_RELEASE);
}
static struct {unsigned calls,underruns,missing,waiting;} phases_live[17];
/* Worker-owned. Read only at a parked handoff or after join. */
extern unsigned asset_stats_live[9],stream_stats_live[9],prefetch_stats_live[6];
typedef struct {
    unsigned id,ctx,gap,before,after,cost;
    unsigned mix,cd,bank,sync,history,raw;
} Refill_live;
static Refill_live refills_live[128];
static unsigned pump_id_live,prev_live,slow_live,low_live,peak_gap_live,logged_live;
typedef struct {unsigned context,callback,missing,pump;} Starve_live;
static Starve_live events_live[128];
static void SDLCALL play_live(void *unused,Uint8 *dst,int bytes){
    (void)unused;
    if(bytes<=0)return;
    if(bytes%4){memset(dst,0,bytes);return;}
    unsigned ctx=__atomic_load_n(&context_live,__ATOMIC_ACQUIRE);
    unsigned idx=ctx && (ctx&63u)<16?(ctx&63u):16;
    unsigned before=ring_live.missing;
    consume_live(&ring_live,dst,(unsigned)bytes/4);
    ++phases_live[idx].calls;
    unsigned lost=ring_live.missing-before;
    if(lost){
        __atomic_store_n(&hud_lost_live,ring_live.underruns,__ATOMIC_RELEASE);
        ++phases_live[idx].underruns;
        phases_live[idx].missing+=lost;
        events_live[(ring_live.underruns-1)%128]=(Starve_live){ctx,ring_live.callbacks,lost,__atomic_load_n(&pump_id_live,__ATOMIC_ACQUIRE)};
    }else if(!ring_live.primed)phases_live[idx].waiting+=(unsigned)bytes/4;
}
#include "platform_output.inc"
/* Only called after the game worker regains sole ownership of the guest. */
static int silent_live(Ring_live *r,const short *pcm){
    if(queued_live(r)>CAP_live-800)return 0;
    unsigned off=r->head&(CAP_live-1),n=CAP_live-off;
    if(n>800)n=800;
    memset(r->data[off],0,n*4);
    if(n<800)memset(r->data,0,(800-n)*4);
    memcpy(r->last,pcm+1468,4);
    __atomic_store_n(&r->head,r->head+800,__ATOMIC_RELEASE);
    ++cost_live.muted;
    return 1;
}
static unsigned rail_run,edge_run,runId_run;
static void pump_live(void){
#ifdef TIME_live
    TIME_live(AudioPump);
#endif
    static short pcm[1470];
    static int running;
    if(!enabled_live || !device_live || running || audio_live.invalid)return;
    running=1;
    uint32_t start=GetTickCount();
    /* All counters are game-worker owned. Snapshot only at pump boundaries. */
    uint32_t prior_mix=audio_live.mix_us,prior_cd=audio_live.cd_us,prior_bank=stream_stats_live[6];
    unsigned prior_sync=prefetch_stats_live[4],prior_history=asset_stats_live[5],prior_raw=asset_stats_live[3];
    unsigned id=__atomic_load_n(&pump_id_live,__ATOMIC_RELAXED)+1;
    unsigned gap=id==1?0:start-prev_live,before=queued_live(&ring_live);
    prev_live=start;
    if(gap>peak_gap_live)peak_gap_live=gap;
    if(!audio_live.started)audio_live.started=start;
    /* Six 1024-frame callbacks can arrive during a 118 ms disc stall.
     * Use spare ring capacity while loading, then let playback drain it. */
    unsigned state=__atomic_load_n(&context_live,__ATOMIC_ACQUIRE)&63u;
    /* The first worker handoff can take 117 ms before frame zero.
     * Prime once for six callbacks. Later refills keep the normal target
     * so the extra lead drains without dropping samples or moving clocks. */
    /* The measured 106352 us title gap can consume five DMA slots.
     * Add a block only if the usual rounded fill would fall short. */
    unsigned target=(state==GS_LEVEL_LOAD || id==1u)?TARGET_live+1600u:
                    state==GS_TITLE?5u*FRAMES_live:TARGET_live;
    _Static_assert(5*FRAMES_live>=TARGET_live && 5*FRAMES_live<=TARGET_live+1600,"title queue");
    _Static_assert(TARGET_live+1600+799<=CAP_live,"loading mix fits ring");
    for(unsigned i=0;i<(target+799)/800 && queued_live(&ring_live)<target;i++){
        uint32_t cd=x_live_cd_cycles;
        uint64_t t=xbox_timing_read_tsc();
        int ok=x_live_game_mix(pcm);
        uint32_t cycles=(uint32_t)(xbox_timing_read_tsc()-t);
        if(ok<=0){audio_live.invalid=ok<0;break;}
        ++pending_frame_live.blocks;
        pending_frame_live.mix+=cycles;
        pending_frame_live.cd+=(uint32_t)(x_live_cd_cycles-cd);
        ++cost_live.blocks;cost_live.mix+=cycles;cost_live.cd+=(uint32_t)(x_live_cd_cycles-cd);
        audio_live.mix_us+=cycles/733;
        audio_live.cd_us+=(x_live_cd_cycles-cd)/733;
        if(cycles>audio_live.worst)audio_live.worst=cycles;
        if(runId_run && audio_live.blocks){
            for(unsigned ch=0;ch<2;ch++){
                int diff=(int)pcm[ch]-ring_live.last[ch];
                unsigned step=diff<0?-diff:diff;
                if(step>edge_run)edge_run=step;
            }
        }
        if(runId_run)for(unsigned j=0;j<1470;j++)
            rail_run+=pcm[j]==32767 || pcm[j]==-32768;
        for(unsigned j=0;j<1470;j++){
            unsigned mag=pcm[j]<0?-(int)pcm[j]:pcm[j];
            if(mag>audio_live.peak)audio_live.peak=mag;
            audio_live.nonzero+=mag!=0;
        }
        if(!(trial_live==SILENT_live?silent_live(&ring_live,pcm):push_live(&ring_live,pcm))){audio_live.invalid=2;break;}
        ++audio_live.blocks;
        if((uint32_t)(GetTickCount()-start)>=12)break;
    }
    unsigned cost=(uint32_t)(GetTickCount()-start);
    audio_live.wall+=cost;
    slow_live+=gap>=80;
    low_live+=before<1024;
    if(gap>=80 || before<1024 || cost>=12 || prior_history!=asset_stats_live[5] || prior_sync!=prefetch_stats_live[4]){
        unsigned ctx=__atomic_load_n(&context_live,__ATOMIC_ACQUIRE);
        refills_live[logged_live++%128]=(Refill_live){id,ctx,gap,before,queued_live(&ring_live),cost,
            (uint32_t)audio_live.mix_us-prior_mix,(uint32_t)audio_live.cd_us-prior_cd,
            stream_stats_live[6]-prior_bank,prefetch_stats_live[4]-prior_sync,
            asset_stats_live[5]-prior_history,asset_stats_live[3]-prior_raw};
    }
    __atomic_store_n(&pump_id_live,id,__ATOMIC_RELEASE);
    service_travel();
    running=0;
}
/* Refill below four callbacks (about 85 ms) before waiting on the
 * renderer. Never prime at this boundary or change the normal target. */
static unsigned rescues_qa;
static void beforePark_qa(void){
    if(device_live && enabled_live && started_travel && !audio_live.invalid &&
       queued_live(&ring_live)<4u*FRAMES_live){
        ++rescues_qa;
        pump_live();
    }
}
static void report_live(void){
    x_live_exported=0;
    stop_output_live();
    FILE *f=fopen(runId_run?"D:\\Audio.txt":"E:\\OpenSpyro_AUDIO.txt","wb");
    if(!f)return;
    output_log_live(f);
    if(runId_run)fprintf(f,"run_id=%u rail_samples=%u peak_block_step=%u\n",runId_run,rail_run,edge_run);
    if(runId_run)fprintf(f,"pack_missing=%u asset_damage=%u prefetch_damage=%u history_mismatch=%u sync_reads=%u max_bank_us=%u\n",
        asset_stats_live[8],asset_stats_live[6],prefetch_stats_live[3],asset_stats_live[5],
        prefetch_stats_live[4],stream_stats_live[7]);
    fprintf(f,"device_error=%u invalid=%u cd_error=%u blocks=%u sample_rate=44100 output_rate=48000 frames_per_block=735\n",
            audio_live.device_error,audio_live.invalid,x_live_cd_error,audio_live.blocks);
    fprintf(f,"elapsed_ms=%u pump_wall_ms=%u mix_us=%u cd_us=%u peak_block_cycles=%u peak_amplitude=%u nonzero_samples=%u\n",
            audio_live.started?(unsigned)(GetTickCount()-audio_live.started):0,audio_live.wall,audio_live.mix_us,
            audio_live.cd_us,audio_live.worst,audio_live.peak,audio_live.nonzero);
    fprintf(f,"callbacks=%u underruns=%u missing_frames=%u queued_frames=%u cd_calls=%u cd_frames=%u\n",
            ring_live.callbacks,ring_live.underruns,ring_live.missing,queued_live(&ring_live),x_live_cd_calls,x_live_cd_frames);
    fprintf(f,"empty_refills_skipped=%u\n",x_live_empty_skips);
    for(unsigned i=0;i<17;i++)if(phases_live[i].calls)
        fprintf(f,"last_state=%d callbacks=%u underruns=%u missing_frames=%u waiting_frames=%u\n",
                i==16?-1:(int)i,phases_live[i].calls,phases_live[i].underruns,phases_live[i].missing,phases_live[i].waiting);
    fprintf(f,"pumps=%u peak_gap_ms=%u gaps_ge_80ms=%u arrivals_lt_1024=%u logged=%u\n",
            __atomic_load_n(&pump_id_live,__ATOMIC_ACQUIRE),peak_gap_live,slow_live,low_live,logged_live);
    for(unsigned i=logged_live>128?logged_live-128:0;i<logged_live;i++){
        Refill_live r=refills_live[i%128];
        fprintf(f,"pump=%u frame=%u state=%d level=%u gap_ms=%u before=%u after=%u cost_ms=%u mix_us=%u cd_us=%u bank_us=%u sync=%u history=%u raw_sectors=%u\n",
                r.id,r.ctx>>14,r.ctx?(int)(r.ctx&63u):-1,(r.ctx>>6)&255u,r.gap,r.before,r.after,r.cost,
                r.mix,r.cd,r.bank,r.sync,r.history,r.raw);
    }
    unsigned total=ring_live.underruns;
    for(unsigned i=total>128?total-128:0;i<total;i++){
        Starve_live e=events_live[i%128];
        fprintf(f,"callback=%u last_frame=%u state=%d level=%u missing_frames=%u last_complete_pump=%u\n",
                e.callback,e.context>>14,e.context?(int)(e.context&63u):-1,(e.context>>6)&255u,e.missing,e.pump);
    }
    if(runId_run)fprintf(f,"audio_end=%u\n",runId_run);
    int ok=!ferror(f);
    x_live_exported=fclose(f)==0 && ok;
}
