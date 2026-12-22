#include "../renderer/profile.inc"
extern unsigned fast_stream;
unsigned gaps_dual[4];
static unsigned char gemFlags_session[KEYS_tour];
extern unsigned clear_render[2];
static unsigned drain_stream;
/* Only the uncapped GPU sweep, stored separately to keep Key_tour compact. */
extern unsigned actorStats_launch[4],gemStats_sample[6],miss_sample[4];
static unsigned startDraw_match,verify_match,checked_match;
extern unsigned actorReuse_measure,actorNew_measure;
static unsigned tourResult_launch,flags_launch,direct_launch,fallback_launch;
static void record_tour(const TitleRow *r){
    static unsigned last_mid,last_end;
    static unsigned prev[8];
    unsigned counters[]={motion_stats_motion.budget,motion_stats_motion.gpu,motion_stats_motion.cadence,
        motion_stats_motion.by[0].still,motion_stats_motion.by[0].invalid,motion_stats_motion.by[0].split,
        motion_stats_motion.front_drop,motion_stats_motion.lost};
    if(suite_tour.stage!=SCAN_tour || !suite_tour.pending || suite_tour.error)return;
    unsigned tick=suite_tour.tick%PASS_tour,mode=suite_tour.tick/PASS_tour,slot=suite_tour.slot;
    if(sweep_launch && mode==2 && slot<LEVELS_tour){
        static unsigned prevGap[6];
        for(int g=0;g<6;g++){
            unsigned value=g<4?gaps_dual[g]:clear_render[g-4];
            unsigned dt=value-prevGap[g];prevGap[g]=value;
            if(tick>=WARM_tour)metrics_launch.cost_pause[slot*KEYS_tour+tick-WARM_tour][13+g]=us_mixer(dt);
        }
        static unsigned priorActive;
        unsigned active=activeCycles_actor-priorActive;
        priorActive=activeCycles_actor;
        extern unsigned stages_profile[8],wait_cycles_wait,tileCycles_pause;
        if(tick>=WARM_tour){
            uint16_t *sample=metrics_launch.cost_pause[slot*KEYS_tour+tick-WARM_tour];
            sample[10]=us_mixer(pending_frame_live.mix);
            sample[12]=us_mixer(active);
            sample[11]=us_mixer(pending_frame_live.cd);
        }
        static unsigned prior[10];
        for(unsigned j=0;j<10;j++){
            unsigned now=j<8?stages_profile[j]:j==8?wait_cycles_wait:tileCycles_pause;
            unsigned us=(now-prior[j])/733;
            prior[j]=now;
            if(tick>=WARM_tour)metrics_launch.cost_pause[slot*KEYS_tour+tick-WARM_tour][j]=us>65535?65535:us;
        }
    }
    static unsigned priorEndpoints[4];
    unsigned totals[]={motion_stats_motion.expired,motion_stats_motion.retries,motion_stats_motion.busy,motion_stats_motion.cuts};
    unsigned flags=0;
    for(unsigned j=0;j<4;j++){
        if(priorEndpoints[j]!=totals[j])flags|=1u<<j;
        priorEndpoints[j]=totals[j];
    }
    if(sweep_launch && mode==1 && slot<LEVELS_tour && tick>=WARM_tour)
        endpointFlags_pause[slot*KEYS_tour+tick-WARM_tour]=flags;
    if(sweep_launch && mode==4 && tick>=WARM_tour)gemFlags_session[tick-WARM_tour]=flags;
    static unsigned prior_measure[5];
    unsigned cycles_measure[]={detail_sky[6],detail_sky[7],detail_sky[8],detail_sky[9],detail_sky[10]};
    unsigned costs_measure[5];
    for(unsigned i=0;i<5;i++){
        unsigned us=(cycles_measure[i]-prior_measure[i])/733;
        costs_measure[i]=us>65535?65535:us;
        prior_measure[i]=cycles_measure[i];
    }
    static uint64_t last_stream;
    uint64_t now=xbox_timing_read_tsc();
    unsigned elapsed=(unsigned)(now-last_stream)/733;
    last_stream=now;
    fast_stream=sweep_launch?(mode==2):mode>=3?2:mode==2;
    if(slot>=LEVELS_tour || mode>=5 || r->level!=level_tour(slot) || r->demo_mode ||
       r->game_state || (!r->vertices && !(sweep_launch && worldOnlyFrame_scene)) || r->packets>65535 || r->free_pages>65535){
        suite_tour.error=25;return;
    }
    if(!sweep_launch && mode==4){
        if(tick>=WARM_tour)capture_mixer(r,slot,tick-WARM_tour);
    }else if(tick>=WARM_tour){
        if(enabled_motion!=(mode==1 || (sweep_launch && mode==4)) || n_tour!=(slot*(sweep_launch?3:4)+mode)*KEYS_tour+tick-WARM_tour || n_tour>=(sweep_launch?SweepRows_measure:N_tour)){
            suite_tour.error=26;return;
        }
        if(!mode && tick==WARM_tour){
            memcpy(anchors_tour[slot].xyz,suite_tour.xyz,12);
            anchors_tour[slot].yaw=suite_tour.angles[2]&4095;
        }
        if(sweep_launch){
            if(!enabled_world || !frozen_world || !matchesLoadedScene() || camera_world.level!=r->level){
                suite_tour.error=28;return;
            }
            verify_match=1;
            for(unsigned j=0;j<4;j++)metrics_launch.misses[n_tour][j]=miss_sample[j];
            if(n_tour>=BaseRows_sample)memcpy(gemRows_sample[n_tour-BaseRows_sample],gemStats_sample,sizeof gemStats_sample);
            for(unsigned j=0;j<4;j++)metrics_launch.actors[n_tour][j]=actorStats_launch[j];
            metrics_launch.actors[n_tour][4]=actorNew_measure;
            metrics_launch.actors[n_tour][5]=actorReuse_measure;
            for(unsigned j=0;j<3;j++)metrics_launch.actors[n_tour][6+j]=costs_measure[j];
            metrics_launch.timings[n_tour][0]=costs_measure[3];metrics_launch.timings[n_tour][1]=costs_measure[4];
            direct_launch+=actorStats_launch[0]+actorStats_launch[2];
            fallback_launch+=actorStats_launch[1]+actorStats_launch[3];
        }else if(mode==2)atlas_tracked[slot*KEYS_tour+tick-WARM_tour]=(Atlas_tracked){
            discovery_us_live,placement_us_live,refresh_us_live,refill_texels_audio,x_live_saved,placement_mode_live};
        keys_measure[n_tour++]=(Key_tour){title_count,r->ms,pending_frame_live.worker/733,
            r->atlas/733,r->decode/733,(submit_cycles_live-gpu_start_live)/733,r->vertices,
            elapsed,pending_frame_live.vbl/733,pending_frame_live.capture/733,drain_stream/733,
            r->packets,suite_tour.submitted,r->free_pages,r->patches,
            counters[0]-prev[0],counters[1]-prev[1],counters[2]-prev[2],counters[3]-prev[3],
            counters[4]-prev[4],counters[5]-prev[5],counters[6]-prev[6],counters[7]-prev[7],
            submissions_motion,
            motion_stats_motion.midpoints-last_mid,motion_stats_motion.ends-last_end,
            !!(r->missing || r->overflow || r->invalid || r->alloc || r->unsupported)};
    }
    memcpy(prev,counters,sizeof prev);
    drain_stream=0;
    last_mid=motion_stats_motion.midpoints;last_end=motion_stats_motion.ends;
    advance_tour();
}
static void save_tour(FILE *status){
    if(!suite_tour.stage)return;
    if(sweep_launch && !saveModels_pause())logError_world=1;
    unsigned passes=sweep_launch?3:4;
    FILE *f=fopen(sweep_launch?"D:\\Tour.csv":"E:\\OpenSpyro_SCAN.csv","wb");
    int ok=f && fputs("level,mode,key,x,y,z,yaw,frame,wall_ms,worker_us,atlas_us,decode_us,submit_us,vertices,packets,entities,free_pages,patches,submissions,midpoints,endpoints,errors,interval_us,vbl_us,capture_us,prior_drain_us,budget_skip,gpu_busy,cadence_skip,still,invalid_pose,split,front_drop,lost,find_us,place_us,refresh_us,refill_texels,reused_texels,layout,actor_direct,actor_fallback,player_direct,player_fallback,native_verified,terrain_tris,model_points,point_reuse,actor_list_us,actor_emit_us,player_emit_us,gem_slot,gem_solid,gem_blend,gem_mid_faces,gem_missing_history,gem_checked_corners,gem_shift_errors,missing_projection,outside_map,ambiguous_projection,capacity_fallback,expired,retried,present_busy,camera_cut,shadow_us,sprite_us,update_us,lists_us,scene_us,ot_setup_us,portal_sky_us,fx_us,link_us,dispatch_us,page_wait_us,animated_tiles_us,mix_us,cd_nested_us,worker_unattributed_us,worker_active_us,worker_handoff_us,active_unattributed_us,hud_queue_us,overlay_us,display_env_us,disp_only_us,draw_only_us,clear_queue_nested_us,clear_fill_nested_us\n",f)>=0;
    char buf[8192];unsigned used=0;
    for(unsigned i=0;ok && i<n_tour;i++){
        unsigned slot=i/(KEYS_tour*passes),key=i%KEYS_tour;
        const Key_tour *v=keys_measure+i;
        uint16_t *miss=sweep_launch && i<SweepRows_measure?metrics_launch.misses[i]:(uint16_t[4]){0};
        unsigned mode=i/KEYS_tour%passes,gem=0,eyeYaw;
        unsigned *stats=(unsigned[6]){0};
        int eye[3];const int *a;
        if(sweep_launch && i>=BaseRows_sample){
            slot=LEVELS_tour-1;mode=3+(i-BaseRows_sample)/KEYS_tour;
            gem=inspect_sample(key,eye);a=eye;eyeYaw=1024;
            stats=gemRows_sample[i-BaseRows_sample];
        }else{
            a=anchors_tour[slot].xyz;
            eyeYaw=(anchors_tour[slot].yaw+key*(4096/KEYS_tour))&4095;
        }
        uint16_t *m=sweep_launch?metrics_launch.actors[i]:(uint16_t[9]){0};
        flags_launch+=v->errors;
        Atlas_tracked t=!sweep_launch && i/KEYS_tour%passes==2?atlas_tracked[slot*KEYS_tour+key]:(Atlas_tracked){0};
        const uint16_t *st=sweep_launch && mode==2?metrics_launch.cost_pause[slot*KEYS_tour+key]:(uint16_t[19]){0};
        unsigned charged=st[10];
        for(unsigned j=0;j<8;j++)charged+=st[j];
        unsigned rest=sweep_launch && mode==2 && charged<v->worker?v->worker-charged:0;
        unsigned e=sweep_launch && mode==1 && slot<LEVELS_tour?endpointFlags_pause[slot*KEYS_tour+key]:sweep_launch && mode==4?gemFlags_session[key]:0;
        int n=snprintf(buf+used,sizeof buf-used,"%u,%u,%u,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            level_tour(slot),mode,key,a[0],a[1],a[2],eyeYaw,
            v->frame,v->ms,v->worker,v->atlas,v->decode,v->submit,v->vertices,v->packets,
            v->entities,v->pages,v->patches,v->flips,v->mids,v->ends,v->errors,v->interval,v->vbl,v->capture,v->drain,
            v->budget,v->gpu,v->cadence,v->still,v->invalid,v->split,v->front,v->lost,t.find,t.place,t.refresh,t.refill,t.reuse,t.mode,m[0],m[1],m[2],m[3],i<checked_match,i<checked_match?native_match[i]:0,m[4],m[5],m[6],m[7],m[8],gem,stats[0],stats[1],stats[2],stats[3],stats[4],stats[5],miss[0],miss[1],miss[2],miss[3],e&1,(e>>1)&1,(e>>2)&1,(e>>3)&1,sweep_launch?metrics_launch.timings[i][0]:0,sweep_launch?metrics_launch.timings[i][1]:0,st[0],st[1],st[2],st[3],st[4],st[5],st[6],st[7],st[8],st[9],st[10],st[11],rest,st[12],st[12] && v->worker>st[12]?v->worker-st[12]:0,st[12]>charged?st[12]-charged:0,st[13],st[14],st[15]+st[16],st[15],st[16],st[17],st[18]);
        if(n<0 || (unsigned)n>=sizeof buf-used){ok=0;break;}
        used+=(unsigned)n;
        if(used>sizeof buf-650){ok=fwrite(buf,1,used,f)==used;used=0;}
    }
    if(used && ok)ok=fwrite(buf,1,used,f)==used;
    saved_tour=f && fclose(f)==0 && ok;
    if(sweep_launch){tourResult_launch=1;return;}
    saved_tour=save_mixer(status) && saved_tour;
    fprintf(status,"scan_tick=%u issued=%u pending=%u overlaps=%u\n",
        suite_tour.tick,suite_tour.issued,suite_tour.pending,suite_tour.overlaps);
    fprintf(status,"suite_stage=%u slot=%u samples=%u error=%u loader_error=%u saved=%u\n",
        suite_tour.stage,suite_tour.slot,n_tour,suite_tour.error,tour_live.error,saved_tour);
}
