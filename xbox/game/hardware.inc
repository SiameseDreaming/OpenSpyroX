/* Only the opt-in route samples handoffs. No file IO while the worker runs.
 * CD mixing is nested within mixing. Neither includes all game stream work. */
typedef struct {
    unsigned parks,peak,mix,cd,queue,loss,bank,sectors,sync,storyPeak;
    int from,to;
} Timing_run;
static Timing_run timing_run[STEPS_run],before_run;
static void resume_run(void){
    before_run.from=(int)title_word(0x80075864u);
    before_run.mix=audio_live.mix_us;
    before_run.cd=audio_live.cd_us;
    before_run.queue=queued_live(&ring_live);
    before_run.bank=stream_stats_live[6];
    before_run.sectors=asset_stats_live[3];
    before_run.sync=prefetch_stats_live[4];
}
static void park_run(unsigned us){
    Timing_run *p=&timing_run[route_run.step];
    ++p->parks;
    p->loss=__atomic_load_n(&hud_lost_live,__ATOMIC_ACQUIRE);
    if(title_word(0x800757d8)==GS_TITLE && title_word(0x80078d78)==3 &&
       title_word(0x80078d7c)==2 && title_word(0x80078d80)<=121 &&
       us>p->storyPeak)p->storyPeak=us;
    if(us<=p->peak)return;
    p->peak=us;
    p->mix=audio_live.mix_us-before_run.mix;
    p->cd=audio_live.cd_us-before_run.cd;
    p->from=before_run.from;
    p->to=(int)title_word(0x80075864u);
    p->queue=before_run.queue;
    p->bank=stream_stats_live[6]-before_run.bank;
    p->sectors=asset_stats_live[3]-before_run.sectors;
    p->sync=prefetch_stats_live[4]-before_run.sync;
}
static int saveRoute_run(void){
    FILE *f=fopen("D:\\Route.csv","wb");
    if(!f)return 0;
    int ok=fputs("run_id,step,tick,state,parks,peak_worker_us,stream_before,stream_after,"
                 "peak_mix_us,cd_nested_us,queued_before,loss_to_step,charge_ticks,save_enabled,"
                 "done,error,underruns,missing_frames,bank_us,raw_sectors,sync_reads,story_peak_us,extended\n",f)>=0;
    for(unsigned i=0;ok && i<=route_run.step;i++){
        Timing_run *p=&timing_run[i];
        ok=fprintf(f,"%u,%u,%u,%u,%u,%u,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            runId_run,i,i?route_run.entered[i-1]:1,path_run[i],p->parks,p->peak,
            p->from,p->to,p->mix,p->cd,p->queue,p->loss,route_run.charged,
            save_enabled_live,route_run.done,route_run.error,ring_live.underruns,ring_live.missing,
            p->bank,p->sectors,p->sync,p->storyPeak,route_run.extended)>=0;
    }
    return fclose(f)==0 && ok;
}
