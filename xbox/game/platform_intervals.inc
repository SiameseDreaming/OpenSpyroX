/* Join interval costs to the submitted key by frame number. The ordinary
 * FRAME history is intentionally short and would lose the start of a tour. */
typedef struct {
    uint32_t frame,hw,guest,legacy,vbl,worker,capture,empty;
    uint16_t waits,parks;
} Interval_live;
static Interval_live intervals_live[TOUR_KEYS_live+ACTION_CAP_live];
static unsigned char flips_motion[TOUR_KEYS_live+ACTION_CAP_live];
static unsigned char reasons_view[TOUR_KEYS_live+ACTION_CAP_live];
static unsigned interval_count_live,interval_saved_live;
static void benchmark_frame_live(const TitleRow *r,unsigned frame,uint32_t hardware){
    unsigned before=tour_live.samples+act_live.frames;
    if(tour_enabled_live)tour_sample_live(r,frame);
    action_sample_live(r,frame);
    if(tour_live.samples+act_live.frames==before)return;
    if(interval_count_live>=TOUR_KEYS_live+ACTION_CAP_live){action_fail_live(20);return;}
    flips_motion[interval_count_live]=submissions_motion;
    reasons_view[interval_count_live]=empty_reason_view;
    intervals_live[interval_count_live++]=(Interval_live){
        frame,hardware,x_live_query_tick,refresh_live.raw,pending_frame_live.vbl/733,
        pending_frame_live.worker/733,pending_frame_live.capture/733,empty_vbl_frame/733,
        pending_frame_live.waits,pending_frame_live.parks};
}
#ifndef CLOCK_PATH_live
#define CLOCK_PATH_live "E:\\OpenSpyro_CLOCK.csv"
#endif
static void intervals_save_live(void){
    if(!actions_enabled_live)return;
    FILE *f=fopen(CLOCK_PATH_live,"wb");
    if(!f)return;
    int ok=fputs("frame,hardware_tick,guest_tick,legacy_tick,vbl_us,worker_us,capture_us,vbl_waits,parks,empty_reason,empty_us,presentation_us,submissions\n",f)>=0;
    char buf[4096];
    unsigned used=0;
    for(unsigned j=0;ok && j<interval_count_live;j++){
        const Interval_live *r=intervals_live+j;
        unsigned vals[]={r->frame,r->hw,r->guest,r->legacy,r->vbl,r->worker,r->capture,r->waits,r->parks,reasons_view[j],r->empty,r->vbl-r->empty,flips_motion[j]};
        const unsigned columns=sizeof vals/sizeof *vals;
        if(used>sizeof buf-11*columns){ok=fwrite(buf,1,used,f)==used;used=0;}
        for(unsigned i=0;i<columns;i++){
            unsigned v=vals[i],n=0;
            char digits[10];
            do{digits[n++]=(char)('0'+v%10);v/=10;}while(v);
            while(n)buf[used++]=digits[--n];
            buf[used++]=i+1==columns?'\n':',';
        }
    }
    if(used && fwrite(buf,1,used,f)!=used)ok=0;
    interval_saved_live=fclose(f)==0 && ok;
}
