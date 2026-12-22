/* Accumulate only unfiltered ordinary play. This stays small regardless of
 * session length. No logging, allocation or file access on the worker. */
unsigned dispatch_calls_live,matrix_calls_live,world_hits_live,stage_cycles_live[8];
volatile unsigned epoch_live;
static void clear_stages_live(void){
    dispatch_calls_live=matrix_calls_live=world_hits_live=0;
    memset(stage_cycles_live,0,sizeof stage_cycles_live);
}
typedef struct {
    unsigned dispatched,matrices,scratch_hits,stage_us[8],sample_ms,gp0_tenths,capture_us;
    unsigned mix_us,cd_us;
    unsigned frames,ms,worker,slow,packet_frames,records,words;
    unsigned samples,world_us,actor_us,player_us,sky_us,ot_us;
} Play_live;
static Play_live play_levels_live[256];
static unsigned sampling_live;
static Play_live rescue_play_live;
static void observe_live(const TitleRow *r,const TrialCost_live *cost){
    if((r->game_state && r->game_state!=8) || r->demo_mode || !r->level || r->level>=256 ||
       debug_live.mask || debug_live.hud || trial_live!=BULK_live)return;
    Play_live *p=r->game_state==8?&rescue_play_live:&play_levels_live[r->level];
    ++p->frames;
    p->ms+=r->ms;p->worker+=r->worker;p->slow+=r->ms>50;
    p->packet_frames+=cost->records!=0;
    p->records+=cost->records;
    p->words+=cost->words;
    p->dispatched+=dispatch_calls_live;
    p->matrices+=matrix_calls_live;
    p->scratch_hits+=world_hits_live;
    p->mix_us+=(unsigned)(cost->mix/733);
    p->cd_us+=(unsigned)(cost->cd/733);
    if(sampling_live){
        p->sample_ms+=r->worker;
        p->gp0_tenths+=r->gp0;
        p->capture_us+=r->capture/733u;
        for(unsigned i=0;i<8;i++)p->stage_us[i]+=stage_cycles_live[i]/733u;
        ++p->samples;
        p->world_us+=r->world/733u;p->actor_us+=r->actors/733u;
        p->player_us+=r->spyro/733u;p->sky_us+=r->sky/733u;
        p->ot_us+=r->otag/733u;
    }
}
static void play_save_live(FILE *f){
    if(rescue_play_live.frames){
        const Play_live *r=&rescue_play_live;
        fprintf(f,"rescue_frames=%u wall_ms=%u worker_ms=%u over_50ms=%u native_records=%u direct_draws=%u matrix_ops=%u samples=%u\n",
            r->frames,r->ms,r->worker,r->slow,r->records,r->dispatched,r->matrices,r->samples);
    }
    for(unsigned i=1;i<256;i++){
        const Play_live *p=&play_levels_live[i];
        if(!p->frames)continue;
        fprintf(f,"cpu_level=%u direct_draws=%u matrix_ops=%u scratch_hits=%u mix_us=%u cd_us=%u sampled_worker_ms=%u gp0_tenths=%u capture_us=%u update_us=%u lists_us=%u compose_us=%u setup_us=%u portals_us=%u emit_us=%u link_us=%u shim_us=%u\n",
            i,p->dispatched,p->matrices,p->scratch_hits,p->mix_us,p->cd_us,p->sample_ms,
            p->gp0_tenths,p->capture_us,p->stage_us[0],p->stage_us[1],p->stage_us[2],
            p->stage_us[3],p->stage_us[4],p->stage_us[5],p->stage_us[6],p->stage_us[7]);
        fprintf(f,"play_level=%u frames=%u wall_ms=%u worker_ms=%u over_50ms=%u packet_frames=%u native_records=%u copied_words=%u samples=%u world_us=%u actors_us=%u player_us=%u sky_us=%u otag_us=%u\n",
            i,p->frames,p->ms,p->worker,p->slow,p->packet_frames,p->records,p->words,
            p->samples,p->world_us,p->actor_us,p->player_us,p->sky_us,p->ot_us);
    }
}
