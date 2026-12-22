/* Intervals end at the next parked capture. Ignore the first 30 ticks
 * of each mode, including its history and pending-flip handoff. */
typedef struct {
    unsigned frame,phase,tick,enabled,state,sub,ms,flips,mid,ends,worker,atlas,
             decode,submit,packets,vertices,busy,still,invalid,cadence,eligible;
} Sample_route;
static Sample_route samples_route[CAP_route];
static unsigned recorded_route,saved_route;
static void record_route(const TitleRow *r){
    static MotionStats_motion last;
    unsigned k=benchmarkRoute.phase;
    if(!benchmarkRoute.selected)return;
    MotionStats_motion *m=&motion_stats_motion;
    if(k && !benchmarkRoute.error && !benchmarkRoute.done){
        unsigned sub=r->game_state==12?title_word(0x800777e8u):0;
        if(recorded_route>=CAP_route || k>4 || r->level!=10 || r->demo_mode ||
           (k<3?r->game_state!=0:!balloon_live(r->game_state,0,sub))){
            benchmarkRoute.error=8;return;
        }
        unsigned j=k<3?0:12;
#define DIFF_route(field) (m->by[j].field-last.by[j].field)
        samples_route[recorded_route++]=(Sample_route){
            title_count,k,benchmarkRoute.tick,enabled_motion,r->game_state,sub,r->ms,
            submissions_motion,m->midpoints-last.midpoints,m->ends-last.ends,
            pending_frame_live.worker/733,r->atlas/733,r->decode/733,
            (submit_cycles_live-gpu_start_live)/733,r->packets,r->vertices,
            DIFF_route(gpu),DIFF_route(still),DIFF_route(invalid),DIFF_route(cadence),DIFF_route(eligible)};
#undef DIFF_route
    }
    last=*m;
}
static void save_route(FILE *status){
    if(!benchmarkRoute.selected)return;
    FILE *out=fopen("E:\\OpenSpyro_PAIR.csv","wb");
    int ok=out && fputs("frame,phase,tick,enabled,state,sub,wall_ms,submissions,midpoints,endpoints,worker_us,atlas_us,decode_us,submit_us,packets,vertices,busy,still,invalid,cadence,eligible\n",out)>=0;
    for(unsigned k=1;k<=4;k++){
        unsigned n=0,ms=0,subs=0,mids=0,ends=0;
        for(unsigned i=0;i<recorded_route;i++){
            const Sample_route *r=samples_route+i;
            if(r->phase!=k)continue;
            if(ok)ok=fprintf(out,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
                r->frame,k,r->tick,r->enabled,r->state,r->sub,r->ms,r->flips,r->mid,r->ends,
                r->worker,r->atlas,r->decode,r->submit,r->packets,r->vertices,r->busy,
                r->still,r->invalid,r->cadence,r->eligible)>=0;
            if(r->tick>=SETTLE_route){
                n++;ms+=r->ms;subs+=r->flips;mids+=r->mid;ends+=r->ends;
            }
        }
        fprintf(status,"pair_phase=%u frames=%u ms=%u submissions=%u mids=%u ends=%u\n",k,n,ms,subs,mids,ends);
    }
    saved_route=out && fclose(out)==0 && ok;
    fprintf(status,"pair_done=%u error=%u samples=%u approach=%u saved=%u hz60=%u\n",
        benchmarkRoute.done,benchmarkRoute.error,recorded_route,benchmarkRoute.approach,saved_route,align_live);
}
