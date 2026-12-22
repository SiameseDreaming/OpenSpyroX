extern unsigned actorPaths_sky[4];
extern unsigned detail_sky[12];
extern unsigned hash_render[5],badMesh_render,fogDraws_render,unsafe_render;
// UI thread, called only while the worker is parked. Buffer rows until the
// end so console disk latency cannot distort the measured intervals.
static unsigned nativeOnly_scene,uncappedBenchmark;
extern unsigned cacheBytes_uncapped,maskCount_uncapped,skyDraws_uncapped,skyClips_uncapped,portalUs_uncapped;
extern unsigned worldUs_scene,slowUs_scene;
#include "../renderer/report.h"
#ifndef reportRows_pause
static Row_scene reportRows_pause[RowLimit_scene];
#endif
static struct {
    Row_scene last;
    unsigned count,active,done,saved,prev,phase,id,miss,stalls,maxgap,elapsed,total,first;
} report_scene;
extern unsigned wait_cycles_wait,spinHits_profile[2];
static unsigned short hist_profile[End_scene][201];
static uint64_t prev_profile;
static void frame_profile(uint64_t now){
    static unsigned phase;
    if(!report_scene.active||report_scene.phase>=End_scene)return;
    if(prev_profile && phase==report_scene.phase){
        uint64_t bin=(now-prev_profile+366499)/366500;
        hist_profile[phase][bin>200?200:bin]++;
    }
    prev_profile=now;phase=report_scene.phase;
}
static unsigned percentile_profile(unsigned phase,unsigned pct){
    if(phase>=End_scene)return 0;
    unsigned count=0,sum=0;
    for(int i=0;i<=200;i++)count+=hist_profile[phase][i];
    for(int i=0;i<=200;i++){
        sum+=hist_profile[phase][i];
        if(sum*100>=count*pct)return i*500;
    }
    return 0;
}
static int write_scene(void){
    FILE *f=fopen(uncappedBenchmark?"D:\\Raw.csv":"D:\\Bench.csv","w");
    if(!f)return 0;
    int ok=fprintf(f,"phase,case,state,sub,ms,presents,midpoints,terrain,terrain_half,world_submit_us,peak_submit_us,free_kib,models,with_depth,shadows,errors,spyro_inputs,spyro_depth,portal_requests,portal_tris,dynamic_tris,sunny_samples,reuses,timeouts,portal_full,static_full,stream_full,missing_depth,late,lost,cuts,gaps_over_40ms,max_park_ms,eye_x,eye_y,eye_z,miss_mask,result,world_only_total,stop_reason,uncapped,sky_cache_bytes,mask_draws,sky_draws,near_tested_tris,portal_submit_us,init_error,logic_us,entity_lists_us,compose_us,setup_us,portal_worker_us,emit_us,link_us,shim_us,capture_us,page_wait_us,raw_wait_us,sky_rejected,low_bins,unsupported,stale_vertices,matched_vertices,phase_p50_us,phase_p95_us,phase_p99_us,sky_hash0,sky_hash1,sky_hash2,sky_hash3,sky_hash4,bad_mesh_mask,fog_draws,near_survivors,actor_update_us,player_tick_us,camera_us,collision_queries_us,chunk_anim_us,audio_tick_us,actor_lists_us,actor_emit_us,player_emit_us,shadows_us,sprites_us,player_anim_us,model_simple,model_blend,model_clip,model_scalar,checkpoint_bytes\n")>0;
    for(unsigned i=0;i<report_scene.count && ok;i++){
        Row_scene *r=reportRows_pause+i;
        ok=fprintf(f,"%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d",
            names_scene[r->phase],r->id,r->state,r->sub,r->ms,r->frames,r->mid,r->draw,r->half,r->work,r->peak,r->free,r->models,r->depth,r->shadow,r->errors,r->player,r->applied,r->portals,r->tris,r->animated,r->sunny,r->spill,r->timeout,r->cap,r->clip,r->stream,r->missed,r->late,r->lost,r->cut,r->pauses,r->worst,(int)r->eye[0],(int)r->eye[1],(int)r->eye[2],report_scene.miss,report_scene.done,nativeOnly_scene,x_burst_stop_reason,uncappedBenchmark,cacheBytes_uncapped,r->masks,r->skies,r->nearTris,r->portalUs,failure_world)>0;
        for(unsigned j=0;ok && j<16;j++)ok=fprintf(f,",%u",r->stats[j])>0;
        if(ok)ok=fprintf(f,",%u,%u,%u",percentile_profile(r->phase,50),
            percentile_profile(r->phase,95),percentile_profile(r->phase,99))>0;
        if(ok)ok=fprintf(f,",%u,%u,%u,%u,%u,%u,%u,%u",hash_render[0],hash_render[1],hash_render[2],hash_render[3],hash_render[4],badMesh_render,r->stats[16],r->stats[17])>0;
        for(unsigned j=18;ok && j<34;j++)ok=fprintf(f,",%u",r->stats[j])>0;
        if(ok)ok=fprintf(f,",%u\n",checkpoint_phase?bytes_phase:0u)>0;
    }
    return fclose(f)==0 && ok && report_scene.count;
}
static void monitor_scene(void){
    unsigned now=GetTickCount();
    if(!report_scene.first)report_scene.first=now;
    if(failure_world || now-report_scene.first>300000)run_scene.done=3;
    if(!enabled_world && !run_scene.done)return;
    unsigned state=title_word(0x800757d8);
    unsigned sub=state==12?title_word(0x800777e8):state==8?title_word(0x80077058):state==11?title_word(0x80078d00):0;
    Row_scene snap={.phase=run_scene.phase,.id=run_scene.caseId,.state=state,.sub=sub,.ms=now,
        .masks=maskCount_uncapped,.skies=skyDraws_uncapped,.nearTris=skyClips_uncapped,.portalUs=portalUs_uncapped,
        .frames=displays_world,.mid=motion_stats_motion.midpoints,.draw=terrainFrames_world,.half=halfFrames_world,
        .work=worldUs_scene,.models=modelPackets_world,.depth=withDepth_world,.shadow=depthStats_world[1],
        .errors=telemetry_world[8],.player=telemetry_world[20],.applied=telemetry_world[21],.portals=telemetry_world[4],
        .tris=telemetry_world[5],.animated=telemetry_world[6],.sunny=telemetry_world[11],.spill=telemetry_world[18],
        .timeout=telemetry_world[19],.cap=telemetry_world[12],.clip=telemetry_world[14],.stream=telemetry_world[15],
        .late=motion_stats_motion.late,.lost=motion_stats_motion.lost,.cut=motion_stats_motion.cuts};
    memcpy(snap.stats,stages_profile,sizeof stages_profile);
    snap.stats[8]=capture_profile;snap.stats[9]=wait_cycles_wait;snap.stats[10]=drain_profile;
    snap.stats[11]=telemetry_world[27];snap.stats[12]=telemetry_world[25];snap.stats[13]=telemetry_world[26];
    snap.stats[14]=depthStats_world[5];snap.stats[15]=depthStats_world[4];
    snap.stats[16]=fogDraws_render;snap.stats[17]=unsafe_render;
    memcpy(snap.stats+18,detail_sky,sizeof detail_sky);
    memcpy(snap.stats+30,actorPaths_sky,sizeof actorPaths_sky);
    Row_scene *last=&report_scene.last;
    report_scene.phase=snap.phase;report_scene.id=snap.id;
    if(report_scene.active){
        unsigned gap=now-report_scene.prev;
        if(gap>40)report_scene.stalls++;
        if(gap>report_scene.maxgap)report_scene.maxgap=gap;
        report_scene.prev=now;
        if(!run_scene.done && snap.phase==last->phase && snap.id==last->id && snap.state==last->state &&
           snap.sub==last->sub && now-last->ms<2000)return;
    }
    if(report_scene.active || run_scene.done){
        Row_scene *r=&reportRows_pause[report_scene.count++];
        if(!report_scene.active)*last=snap;
        *r=*last;
#define DELTA_scene(field) r->field=snap.field-last->field
        DELTA_scene(ms);DELTA_scene(frames);DELTA_scene(mid);DELTA_scene(draw);DELTA_scene(half);DELTA_scene(work);
        DELTA_scene(models);DELTA_scene(depth);DELTA_scene(shadow);DELTA_scene(errors);DELTA_scene(player);
        DELTA_scene(applied);DELTA_scene(portals);DELTA_scene(tris);DELTA_scene(animated);DELTA_scene(sunny);
        DELTA_scene(spill);DELTA_scene(timeout);DELTA_scene(cap);DELTA_scene(clip);DELTA_scene(stream);
        DELTA_scene(late);DELTA_scene(lost);DELTA_scene(cut);
        DELTA_scene(masks);DELTA_scene(skies);DELTA_scene(nearTris);DELTA_scene(portalUs);
        for(unsigned j=0;j<34;j++){
            DELTA_scene(stats[j]);
            if(j<11 || (j>=18 && j<30))r->stats[j]/=733;
        }
#undef DELTA_scene
        if(r->phase!=Warm_scene){report_scene.elapsed+=r->ms;report_scene.total+=uncappedBenchmark?r->draw:r->frames;}
        r->missed=r->models-r->depth;r->peak=slowUs_scene;r->pauses=report_scene.stalls;r->worst=report_scene.maxgap;
        MM_STATISTICS mem={0};mem.Length=sizeof mem;MmQueryStatistics(&mem);r->free=mem.AvailablePages*4;
        for(int k=0;k<3;k++)r->eye[k]=camera_world.eye[k];
        if(report_scene.count>=RowLimit_scene)run_scene.done=4;
    }
    report_scene.active=1;report_scene.prev=now;*last=snap;
    slowUs_scene=report_scene.stalls=report_scene.maxgap=0;
    if(run_scene.done){
        report_scene.miss=run_scene.miss;report_scene.done=run_scene.done;
        unsigned tested=0;
        for(unsigned i=0;i<report_scene.count;i++){
            const Row_scene *r=&reportRows_pause[i];
            if(!r->draw || (!uncappedBenchmark && !r->half))continue;
            if((r->phase==Dragon_scene && r->state!=8) || (r->phase==Fairy_scene && r->state!=11) ||
               (r->phase==Balloon_scene && (r->state!=12 || r->sub!=1)) ||
               (r->phase==Gate_scene && !r->sunny) || (r->phase==Shadow_scene && !r->applied) ||
               (r->phase==Portals_scene && !r->tris))continue;
            tested|=1u<<r->phase;
        }
        report_scene.miss|=510u&~tested;
        if(!telemetry_world[11])report_scene.miss|=1u<<Gate_scene;
        if(!telemetry_world[5] || !maskCount_uncapped || !skyDraws_uncapped)report_scene.miss|=1u<<Portals_scene;
        if(!telemetry_world[21])report_scene.miss|=1u<<Shadow_scene;
        if(!terrainFrames_world || (!uncappedBenchmark && !halfFrames_world) || telemetry_world[8] || telemetry_world[19])report_scene.miss|=512;
        if(spin_profile && (spinHits_profile[0]<240 || spinHits_profile[1]<240))report_scene.miss|=1u<<Portals_scene;
        report_scene.saved=write_scene();
    }
}
