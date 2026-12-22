// Sample at cooperative parks. The most recent submitted world is recorded
// separately from the requested scene so a loading frame cannot prove coverage.
extern unsigned xbox_vram_load_calls(void),xbox_vram_clear_calls(void),xbox_vram_last_colour(void);
extern unsigned skyFrames_render,worldUs_scene;
extern unsigned filmMoved_render[2],sharedCorners_render,native_live,loops_live;
static unsigned sceneMask_render,peakWorker_session;
// Keep file access off the single-refresh flight path. Each story has
// four regular samples. A bounded buffer can drain early on longer loads.
static char pending_session[4096];
static unsigned used_session;

static unsigned workerUs_render,workerParks_render;
static void sceneLog_render(void){
    static unsigned session,ticks,priorState=~0u,priorSub,priorId,priorFade;
    unsigned state=title_word(0x800757d8),id=title_word(0x8007566c);
    unsigned sub=state==13?title_word(0x80078d78):state==12?title_word(0x800777e8):0;
    unsigned fade=title_word(0x80075918),level=title_word(0x8007596c);
    unsigned faded=!!fade;
    static unsigned priorStage;
    unsigned stage=state==13 && sub==3 ? title_word(0x80078d7c) : 0;
    unsigned timer=stage==2 ? title_word(0x80078d80) : 0;
    if(!filmDone_render && state==priorState && sub==priorSub && id==priorId && faded==priorFade && stage==priorStage && ++ticks<120)return;
    priorStage=stage;priorState=state;priorSub=sub;priorId=id;priorFade=faded;ticks=0;
    unsigned now=GetTickCount();
    static int started;
    if(!session)session=now|1;
    VIDEO_MODE video=XVideoGetMode();
    MM_STATISTICS mem={0};mem.Length=sizeof mem;MmQueryStatistics(&mem);
    for(unsigned j=0;j<4;j++)if(cinemaDraws_render[j])sceneMask_render|=1u<<j;
    char row[800];
    int len=snprintf(row,sizeof row,"%u,%u,%s,%u,%u,%u,%u,%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d\n",
        session,now,sceneName_render(state,sub,id),state,sub,id,level,currentKey_render(),loaded_match,
        failure_world,levelDraw_match,terrainFrames_world,halfFrames_world,
        cinemaDraws_render[0],cinemaDraws_render[1],cinemaDraws_render[2],cinemaDraws_render[3],
        xbox_vram_load_calls(),xbox_vram_clear_calls(),xbox_vram_last_colour(),fade,
        title_word(0x8007575c),title_word(0x800756ac),requests_render,worldSkipped_world,
        skySkipped_world,skyFrames_render,modelPackets_world,withDepth_world,directFaces_pause,
        displays_world,motion_stats_motion.midpoints,motion_stats_motion.ends,motion_stats_motion.front_drop,
        worldUs_scene,pb_get_vbl_counter(),filmDone_render,workerUs_render,workerParks_render,
        trackStats_render[0],trackStats_render[1],trackStats_render[2],trackStats_render[3],trackStats_render[4],
        filmMoved_render[0],filmMoved_render[1],native_live,loops_live,sharedCorners_render,
        (unsigned)video.width,(unsigned)video.height,(unsigned)video.bpp,(unsigned)video.refresh,
        (unsigned)mem.AvailablePages*4,bridgeDraws_render,save_enabled_live,stage,timer,peakWorker_session,(int)title_word(0x80075864));
    peakWorker_session=0;
    if(len<=0 || (unsigned)len>=sizeof row){logError_world=1;return;}
    memcpy(pending_session+used_session,row,len);
    used_session+=len;
    if(state==13 && sub==3 && !filmDone_render && used_session<=sizeof pending_session-sizeof row)return;
    FILE *f=fopen(cinema_render?"D:\\Scenes.csv":"D:\\PlayScenes.csv",started?"a":"w");
    if(!f){logError_world=1;used_session=0;return;}
    if(!started && fputs("session,ms,scene,state,sub,cutscene_id,level,world_key,loaded_key,prepare_error,last_submitted_key,terrain_total,half_total,title_draws,opening_draws,ending_draws,loot_draws,loads,clears,last_clear_rgb555,screen_fade,fade_progress,transition_phase,world_requests,world_bypassed,sky_bypassed,sky_draws,model_packets,depth_packets,direct_faces,submissions,midpoints,endpoints,front_drops,world_submit_us,vblanks,finished,worker_elapsed_us,worker_parks,script_spans,script_pairs,animation_boundaries,paired_vertices,moving_vertices,moved_corners,fixed_camera_moved_corners,native_mask,loop_mask,shared_corners,width,height,bpp,refresh_hz,free_kib,artisans_draws,save_enabled,story_stage,story_tick,peak_worker_us,cd_state\n",f)<0)logError_world=1;
    started=1;
    if(fwrite(pending_session,1,used_session,f)!=used_session)logError_world=1;
    used_session=0;
    if(fclose(f))logError_world=1;
}
