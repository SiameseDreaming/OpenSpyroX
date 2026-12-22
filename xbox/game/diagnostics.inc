extern unsigned pauses_pause[5],shadowStats_pause[2],localStats_pause[3];
extern unsigned modelStats_pause[5],reject_pause[5];
extern unsigned effect_pause[3];
#include "../renderer/history.h"
extern unsigned animated_pause[3],reuse_pause[4];
extern unsigned streamed_actor,dualTriangles_dual;
extern unsigned floorStats_pause[3],directFaces_pause,outerRecovered_pause;
static int saveModels_pause(void){
    static unsigned prior[1025],header,session;
    if(!header){
        session=GetTickCount();
        FILE *old=fopen("D:\\Models.csv","rb");
        if(old){header=fgetc(old)!=EOF;fclose(old);}
    }
    FILE *out=fopen("D:\\Models.csv","a");
    if(!out)return 0;
    int ok=header || fputs("session,tour,level,layer,model,draws,vertices,paired,remapped,frame_updates,uv_updates,texture_errors,atlas_hits,tile_decodes,atlas_fences,spark_depth,gem_faces,gem_misses,actor_native_corners,player_native_corners,ambiguous_recovered,identity_rejects,native_motion,dots_emitted,dots_tagged,dots_dropped,actor_shadow_packets,shadow_midpoints,native_snapshots,native_strips,fallback_strips,no_geometry,chain_limit,multiple_owners,missing_owner,depth_spread,pause_events,backdrop_matches,local_hits,local_inserts,local_overflow,player_floor,actor_floor,floor_unresolved,fused_faces,outer_player_corners,streamed_triangles,dual_triangles,last_type,last_anim,last_mode,charge_draws,no_prior,topology_changes,unmapped,wide_motion,rejected_motion\n",out)>=0;
    static unsigned oldPause[5];
    unsigned force=memcmp(oldPause,pauses_pause,sizeof oldPause)!=0;
    for(unsigned i=0;i<1025 && ok;i++){
        Model_pause *r=models_pause+i;
        if(r->draws==prior[i] && !(force && r->draws))continue;
        force=0;
        ok=fprintf(out,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",session,sweep_launch,r->level,r->layer,r->model,r->draws,r->vertices,r->paired,r->remapped,animated_pause[0],animated_pause[1],animated_pause[2],reuse_pause[0],reuse_pause[1],reuse_pause[2],effect_pause[0],effect_pause[1],effect_pause[2],modelStats_pause[0],modelStats_pause[1],modelStats_pause[2],modelStats_pause[3],modelStats_pause[4],dotStats_pause[0],dotStats_pause[1],dotStats_pause[2],shadowStats_pause[0],shadowStats_pause[1],pauses_pause[0],pauses_pause[1],pauses_pause[2],reject_pause[0],reject_pause[1],reject_pause[2],reject_pause[3],reject_pause[4],pauses_pause[3],pauses_pause[4],localStats_pause[0],localStats_pause[1],localStats_pause[2],floorStats_pause[0],floorStats_pause[1],floorStats_pause[2],directFaces_pause,outerRecovered_pause,streamed_actor,dualTriangles_dual,r->type,r->anim,r->mode,r->charge,r->noPrior,r->changed,r->unmapped,r->wide,r->tooFast)>=0;
    }
    if(fclose(out) || !ok)return 0;
    memcpy(oldPause,pauses_pause,sizeof oldPause);
    header=1;
    for(unsigned i=0;i<1025;i++)prior[i]=models_pause[i].draws;
    return 1;
}
