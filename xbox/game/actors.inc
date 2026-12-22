#include "../renderer/mesh.h"
#include "active.h"
#include "../travel/route.h"
#include "../renderer/play.h"
#include "../renderer/camera.h"
#include "../renderer/dynamic.h"
#include "../renderer/portal.h"
#include "../renderer/pause_world.h"
typedef struct { Camera_model end,half; unsigned fade_travel,halfFade_travel,color_travel,live,capture_match,level_match; Sample_world current,between; Surface_world surface,halfSurface; } Game_world;
static Sample_world priorSample_world;
static const Sample_world *sampleDraw_world;
static const Surface_world *surfaceDraw_world;
unsigned capture_match;
static Game_world scenes_world[2];
static Camera_motion prior_world;
static Surface_world priorSurface_render;
static void drawWorld_model(const Camera_model *);
static void poseGame_world(Camera_model *out,const Camera_motion *pose,float sx,float sy){
    float *axes[]={out->right,out->down,out->forward};
    for(unsigned i=0;i<3;i++){
        const int16_t *r=pose->rot+3*i;
        axes[i][0]=r[2]/4096.f;
        axes[i][1]=-r[0]/4096.f;
        axes[i][2]=-r[1]/4096.f;
        out->eye[i]=(float)(pose->eye[i]&~3);
    }
    out->fx=341.f*sx;
    out->fy=341.f*.625f*sy;
}
static void scene_world(unsigned page,const X_live_Viewport *v){
    Game_world *s=&scenes_world[page];
    s->live=frozen_world;
    s->fade_travel=camera_world.level>=512?camera_world.scroll:0;
    s->color_travel=camera_world.page;
    s->halfFade_travel=s->fade_travel;
    s->capture_match=capture_match;s->level_match=camera_world.level;
    if(!s->live){prior_world.level=0;return;}
    float sx=v->width?v->sx:640.f/(present_wide_live?684.f:512.f);
    float sy=v->height?v->sy:480.f/224.f;
    poseGame_world(&s->end,&camera_world,sx,sy);
    s->half=s->end;
    if(prior_world.level==camera_world.level && prior_world.level && mid_motion.build){
        if(camera_world.level==524)s->halfFade_travel=(prior_world.scroll+s->fade_travel)/2;
        Camera_model a;
        poseGame_world(&a,&prior_world,sx,sy);
        for(unsigned i=0;i<3;i++){
            s->half.eye[i]=(a.eye[i]+s->end.eye[i])*.5f;
            s->half.right[i]=(a.right[i]+s->end.right[i])*.5f;
            s->half.down[i]=(a.down[i]+s->end.down[i])*.5f;
            s->half.forward[i]=(a.forward[i]+s->end.forward[i])*.5f;
        }
    }
    memset(&s->surface,0,sizeof s->surface);
    if(camera_world.level>=256){
        s->current.count=s->current.used=s->current.dirty=0;
        s->between.count=s->between.used=s->between.dirty=0;
    }else if(levelRam_world){
#ifdef WATER_pause
        uint64_t startTile=xbox_timing_read_tsc();
        refresh_pause(levelRam_world);
        tileCycles_pause+=(unsigned)(xbox_timing_read_tsc()-startTile);
#endif
        if(!sample_world(&s->current,levelRam_world)){s->current.count=s->current.used=s->current.dirty=0;telemetry_world[13]++;telemetry_world[8]++;}
        if(prior_world.level==camera_world.level && prior_world.level && mid_motion.build)average_world(&s->between,&priorSample_world,&s->current);
        else if(mid_motion.build)sampleCopy_pause(&s->between,&s->current);
        for(unsigned k=0;k<s->current.count;k++)if(s->current.track[k].id==144 && (s->current.dirty&(1u<<k)))telemetry_world[11]++;
        if(s->current.used && memcmp(priorSample_world.xyz,s->current.xyz,s->current.used*12))telemetry_world[7]++;
        sampleCopy_pause(&priorSample_world,&s->current);
        if(rings_world.mask)snapshot_uncapped(&s->surface,levelRam_world,&rings_world);
    }
    if(mid_motion.build)s->halfSurface=s->surface;
    if(prior_world.level==camera_world.level && prior_world.level && mid_motion.build && priorSurface_render.captured && s->surface.captured){
        for(int k=0;k<3;k++)for(int j=0;j<3;j++)
            s->halfSurface.rot[k][j]=(s->surface.rot[k][j]+priorSurface_render.rot[k][j])*.5f;
    }
    priorSurface_render=s->surface;
    prior_world=camera_world;
}
// Model depth travels in the spare UV lane while motion still uses packet_z.
// Keep painter ordering among actors. Only the terrain writes the depth buffer.
unsigned actorPaths_sky[4];
static inline float projectDepth_sky(unsigned z){
    return z>65?16777215.f*(1.f-64.f/(float)(z-1)):0;
}
static unsigned depthGame_world(const uint32_t *r,X_gpu_GpuVertex *v,unsigned n,int paired){
    unsigned id=r[0],layer=captured_layer_live(id);
    unsigned model=layer>=PRIMARY_live && layer<=PLAYER_live;
    unsigned total=0,known=0,depth[4]={0};
    if(id<PRECISION_SLOTS_live && layer!=TERRAIN_live){
        unsigned count=(r[5]&8)?4:3;
        for(unsigned j=0;j<count;j++){
            depth[j]=layer==SKY_motion?precision_live.packet_z[id][j]:capturedZ_world[id][j];
            if(depth[j]){total+=depth[j];known++;}
        }
        if(model){modelPackets_world++;withDepth_world+=!!known;}
    }
    unsigned count=paired?4:n;
    // Sprites, flat actors and coarse fallback packets often share one Z.
    // Project the shared depth once, preserving the original UV lane.
    if(!known || (depth[0] && depth[1]==depth[0] && depth[2]==depth[0] &&
                  (count<=3 || depth[3]==depth[0]))){
        float z=projectDepth_sky(depth[0]);
        for(unsigned j=0;j<count;j++)v[j].uv[2]=z;
        return model;
    }
    // Expanded quads reuse corners 1 and 2 of the first triangle.
    if(count==6 && known==4 && !paired){
        for(unsigned j=0;j<3;j++)v[j].uv[2]=projectDepth_sky(depth[j]);
        v[3].uv[2]=v[1].uv[2];
        v[4].uv[2]=v[2].uv[2];
        v[5].uv[2]=projectDepth_sky(depth[3]);
        return model;
    }
    for(unsigned j=0;j<count;j++){
        unsigned k=paired||j<3?j:j-2;
        unsigned z=k<4?depth[k]:0;
        if(!z && known)z=total/known;
        v[j].uv[2]=projectDepth_sky(z);
    }
    return model;
}
