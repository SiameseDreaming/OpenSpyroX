#include "../renderer/zone.h"
#include "../renderer/sky.h"
#include <stdlib.h>
extern unsigned atlas_terrain(uint32_t *,const uint32_t *,unsigned,unsigned,unsigned);

static X_gpu_GpuVertex *nativeV_world;
static uint32_t *nativeT_world;
static unsigned compact_world;
#include "../renderer/water.h"
extern unsigned tile_pause(uint32_t *,const uint32_t *,unsigned,unsigned,unsigned);
#include "../renderer/resident.inc"
static unsigned scratch_world=WINDOW_window,capacity_world=X_capture_MAX_VERTICES;
unsigned skyColor_camera,drawn_camera,chunks_camera,linear_camera=1,cull_camera=1;
unsigned showSky_layer=1;
static unsigned extra_camera,base_camera;
static Floor_mesh floorMap_mesh;
int activeZone_mesh=-1;
unsigned reverse_mesh,zones_mesh=1,removed_mesh,near_mesh,runs_mesh;
static int lastCell_mesh[3]={-1,-1,-1};
static void selectZone_mesh(const float *eye){
    int x=(int)eye[0]>>4,y=(int)eye[1]>>4,z=(int)eye[2]>>4;
    if(x==lastCell_mesh[0]&&y==lastCell_mesh[1]&&z==lastCell_mesh[2])return;
    lastCell_mesh[0]=x;lastCell_mesh[1]=y;lastCell_mesh[2]=z;
    activeZone_mesh=zone_mesh(&floorMap_mesh,x,y,z);
}

#include "../menus/diagonal.h"
int prepare_terrain(const uint8_t *ram){
    if(!init_buffers())return -1;
    if(!nativeV_world){nativeV_world=vertex_pages[0];nativeT_world=texture_pages[0];}
    if(!cache_terrain)cache_terrain=malloc(sizeof *cache_terrain);
    if(!cache_terrain)return -2;
    grid_actor.mesh=NULL;
    unsigned state=*span_terrain(ram,0x800757d8,1);
    int travel=compact_world && key_travel(state,*span_terrain(ram,0x800777e8,1),0,0)>=512;
    int reduced=compact_world && (state==13 || state==14 || state==15 || travel);
    if(travel){
        cache_terrain->count=cache_terrain->faces=cache_terrain->chunks=cache_terrain->tiles=cache_terrain->large=0;
    }else{
        if(!decode_terrain(cache_terrain,ram))return -3;

    }
    if(compact_world){
        int error=prepareTracks_render(cache_terrain,ram,&priorSample_world,reduced);
        if(error)return error;
    }
    const uint32_t *world=span_terrain(ram,0x800785a8,9);
    if(compact_world)priorSample_world.dirty=dirty_world(&priorSample_world);
    if(!travel && !atlas_terrain(nativeT_world,span_terrain(ram,world[7],42*world[8]),world[8],cache_terrain->large,compact_world))return -4;
    if(reduced){
        memset(&water_pause,0,sizeof water_pause);
        memset(&floorMap_mesh,0,sizeof floorMap_mesh);
    }else{
        load_pause(&water_pause,ram);animated_pause[2]+=water_pause.errors;
        if(!floor_mesh(&floorMap_mesh,ram))return -6;
    }
    if(!reduced && compact_world)matchFloors_ui(cache_terrain,ram,&floorMap_mesh);
    if(!travel)indexFloor_actor(cache_terrain);
    beginAtlas_pause();
    if(travel || state==15){
        if(!activeSky_travel(cache_terrain,ram) || (travel && !cache_terrain->skyEnd))return -5;
    }else if(!sky_camera(cache_terrain,ram))return -5;
    unsigned tile=cache_terrain->tiles;
    if(!travel && tile<128){for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++)
        if(compact_world)((uint16_t*)nativeT_world)[xbox_gpu_morton9(tile%8*64+x,tile/8*64+y)]=0xc210;
        else nativeT_world[xbox_gpu_morton9(tile%8*64+x,tile/8*64+y)]=0xff808080;
    }
    unsigned col=cache_terrain->tint;
    skyColor_camera=0xff000000|((col&255)<<16)|(col&0xff00)|((col>>16)&255);
    for(unsigned i=0;i<cache_terrain->skyEnd;i++){
        Vertex_terrain v=expand_sky(cache_terrain->v+i);
        memcpy(nativeV_world+i,&v,sizeof v);
    }
    buildSky_sky(cache_terrain);
    __asm__ volatile("sfence":::"memory");
    return (travel?cache_terrain->skyEnd:cache_terrain->count)/3;
}

static void bind_terrain(unsigned first){
    const float *v=(const float *)(void *)&nativeV_world[first];
    attrib(0,3,v);attrib(3,3,v+3);attrib(9,2,v+6);
    flush_words_live();
    vertex_break_live(0);
}

#include "../renderer/camera.h"
#include "../renderer/batch.inc"
static void emit_model(const Slice_model *list,unsigned n){
    uint32_t *p=begin_words_live();
    p=pb_push1(p,NV097_SET_BEGIN_END,NV097_SET_BEGIN_END_OP_TRIANGLES);
    for(unsigned j=0;j<n;j++)
        p=pb_push1(p,0x40000000u|NV097_DRAW_ARRAYS,
            MASK(NV097_DRAW_ARRAYS_COUNT,list[j].count-1)|
            MASK(NV097_DRAW_ARRAYS_START_INDEX,list[j].first));
    p=pb_push1(p,NV097_SET_BEGIN_END,NV097_SET_BEGIN_END_OP_END);
    end_block_live(p);
}
unsigned fog_model=0,terrainGroups_model;
static int retire_sky(void){
    drain_model();
    if(extra_camera){
        __asm__ volatile("sfence":::"memory");
        bind_terrain(base_camera);
        runs_mesh+=queue_model(0,extra_camera);
        drawn_camera+=extra_camera/3;
        drain_model();
    }
    flush_words_live();
    int idle=x_live_idle();
    bind_terrain(0);
    return idle;
}
#include "../renderer/spill.inc"
#define SKY_RANGES_sky
#include "../renderer/range.inc"
#include "../renderer/stream.inc"

static void pass_camera(const Camera_model *view,int sky){
    const float *eye=view->eye;
    float matrix[5][4];
    projection_model(view,sky,matrix);
    float *depth=matrix[2];
    // A common scale leaves projected XYZ unchanged and keeps Q near unity.
    float constants[6][4]={0};
    memcpy(constants,matrix,4*sizeof matrix[0]);
    // Put visibility in diffuse alpha. Keep texture alpha for cutouts.
    if(!sky && fog_model){
        for(unsigned i=0;i<4;i++)constants[4][i]=((i==3?100000.f:0)-depth[i])/72000.f;
    }else constants[4][3]=sky && skyOnly_travel?1.f-skyFade_travel/4096.f:1;
    constants[5][0]=1;
    for(unsigned i=0;i<4;i++)for(unsigned j=0;j<4;j++)constants[i][j]*=1.f/4096;

    uint32_t *p=beginDirectSubmission();
    p=pb_push1(p,NV097_SET_CULL_FACE_ENABLE,0);
    p=pb_push1(p,NV097_SET_BLEND_ENABLE,0);
    p=pb_push1(p,NV097_SET_STENCIL_TEST_ENABLE,0);
    p=pb_push1(p,NV097_SET_DEPTH_TEST_ENABLE,!sky);
    p=pb_push1(p,NV097_SET_DEPTH_FUNC,NV097_SET_DEPTH_FUNC_V_LEQUAL);
    p=pb_push1(p,NV097_SET_DEPTH_MASK,!sky);
    p=pb_push1(p,NV097_SET_TRANSFORM_CONSTANT_LOAD,96);
    pb_push(p++,NV097_SET_TRANSFORM_CONSTANT,24);
    memcpy(p,constants,sizeof constants);p+=24;
    pb_push(p++,NV097_SET_VERTEX_DATA_ARRAY_FORMAT,16);
    for(unsigned i=0;i<16;i++)*p++=NV097_SET_VERTEX_DATA_ARRAY_FORMAT_TYPE_F;
    pb_end(p);
    texture_stage(!sky);set_cutout(!sky);upload_pixel_shader(!sky);
    bind_terrain(0);
    if((!sky && fog_model) || (sky && skyOnly_travel && skyFade_travel)){
        unsigned tint=sky ? (0xff000000|((skyTint_travel&255)<<16)|(skyTint_travel&0xff00)|((skyTint_travel>>16)&255)) : skyColor_camera;
        p=beginDirectSubmission();
        // Final RGB = diffuse.a * modulated RGB + (1-diffuse.a) * level tint.
        p=pb_push1(p,NV097_SET_COMBINER_ALPHA_OCW,0);
        p=pb_push1(p,NV097_SET_SPECULAR_FOG_FACTOR,tint);
        p=pb_push1(p,NV097_SET_COMBINER_SPECULAR_FOG_CW0,
            MASK(NV097_SET_COMBINER_SPECULAR_FOG_CW0_A_SOURCE,4)|
            NV097_SET_COMBINER_SPECULAR_FOG_CW0_A_ALPHA|
            MASK(NV097_SET_COMBINER_SPECULAR_FOG_CW0_B_SOURCE,4)|
            MASK(NV097_SET_COMBINER_SPECULAR_FOG_CW0_C_SOURCE,1));
        p=pb_push1(p,NV097_SET_COMBINER_SPECULAR_FOG_CW1,
            MASK(NV097_SET_COMBINER_SPECULAR_FOG_CW1_G_SOURCE,8)|
            NV097_SET_COMBINER_SPECULAR_FOG_CW1_G_ALPHA);
        pb_end(p);
    }
    groups_model=0;
    if(sky)base_camera=scratch_world;
    else base_camera+=extra_camera;
    extra_camera=drawn_camera=0;
    if(sky)skyRanges_sky(matrix,eye);
    else {
        chunks_camera=removed_mesh=near_mesh=runs_mesh=0;
        selectZone_mesh(eye);
        if(sampleDraw_world && sampleDraw_world->count)stream_world(matrix);
        for(unsigned step=0;step<cache_terrain->chunks;step++){
            unsigned i=reverse_mesh?cache_terrain->chunks-1-step:step;
            if(sampleDraw_world && (sampleDraw_world->dirty&mask_world[i]))continue;
            if(zones_mesh && activeZone_mesh>=0 && !floorMap_mesh.visible[activeZone_mesh][i]){
                removed_mesh++;
                continue;
            }
            if(!visible_camera(cache_terrain->bounds[i].xyz,cache_terrain->bounds[i].radius,eye,matrix))continue;
            chunks_camera++;
            const float *centre=cache_terrain->bounds[i].xyz;
            float distance=depth[0]*centre[0]+depth[1]*centre[1]+depth[2]*centre[2]+depth[3];
            int crossing=distance-cache_terrain->bounds[i].radius<=Near_terrain+1;
            near_mesh+=crossing;
            unsigned begin=cache_terrain->bounds[i].start,end=cache_terrain->bounds[i].end;
            if(!crossing && !cull_camera && !water_pause.count){
                runs_mesh+=queue_model(begin,end);
                drawn_camera+=(end-begin)/3;
            }else range_camera(begin,end,eye,depth,0,crossing);
        }
    }
    drain_model();
    if(extra_camera){
        __asm__ volatile("sfence":::"memory");
        bind_terrain(base_camera);
        runs_mesh+=queue_model(0,extra_camera);
        drawn_camera+=extra_camera/3;
    }
    drain_model();
    if(sky && drawn_camera)skyFrames_render++;
    if(!sky)terrainGroups_model=groups_model;
    set_cutout(0);flush_words_live();
}

#include "../renderer/portal_draw.inc"
unsigned portalUs_uncapped;
static void drawWorld_model(const Camera_model *view){
    if(blocked_sky && x_live_idle())blocked_sky=0;
    texture=nativeT_world;
    setupAtlas_world(compact_world);
    uint32_t *p=beginDirectSubmission();
    // pb_target_back_buffer sets CONTROL0 to 0x00110001 (W buffering).
    // The native VS emits screen Z in Z24 units, constant W and separate UVQ.
    p=pb_push1(p,NV097_SET_CONTROL0,NV097_SET_CONTROL0_TEXTURE_PERSPECTIVE_ENABLE|
               NV097_SET_CONTROL0_STENCIL_WRITE_ENABLE);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_FILTER(0),linear_camera?0x02022000:0x01014000);
    pb_end(p);
    upload_vertex_shader(2);
    if(showSky_layer)pass_camera(view,1);
    else {base_camera=scratch_world;extra_camera=0;}
    if(!skyOnly_travel){
    markAtlas_pause();
    // During capture, let the opaque arch resolve against the portal depth
    // last. Keep gameplay's terrain-first path and scratch allocation order.
    if(!portalFirst_pause)pass_camera(view,0);
    uint64_t begin_uncapped=xbox_timing_read_tsc();
    portals_uncapped(view,surfaceDraw_world);
    portalUs_uncapped+=(unsigned)(xbox_timing_read_tsc()-begin_uncapped)/733;
    if(portalFirst_pause)pass_camera(view,0);
    }
    p=beginDirectSubmission();
    p=pb_push1(p,NV097_SET_DEPTH_TEST_ENABLE,0);
    p=pb_push1(p,NV097_SET_CONTROL0,0x00110001);
    pb_end(p);
}

void terrain_terrain(const float *eye,float c,float s,float cp,float sp){
    Camera_model view={{eye[0],eye[1],eye[2]},{s,-c,0},{c*sp,s*sp,-cp},{c*cp,s*cp,sp},390,390};
    drawWorld_model(&view);
}

void gates_world(uint8_t *out,int zone){
    if((unsigned)zone<floorMap_mesh.zones)memcpy(out,floorMap_mesh.visible[zone],256);
    else {
        memset(out,1,cache_terrain->chunks);
        memset(out+cache_terrain->chunks,0,256-cache_terrain->chunks);
    }
}
int prepareGame_world(const uint8_t *ram){
    if(!init_buffers())return -1;
    // The worker is parked. Fence both GPU pages before changing their shared world.
    if(!x_live_idle())return -11;
    for(unsigned i=0;i<5;i++){
        free(skies_uncapped[i].v);
        skies_uncapped[i]=(Sky_uncapped){0};
    }
    cacheBytes_uncapped=0;
    armPause_pause=savedLevel_pause=readyGray_pause=0;
    presented_pause.level=0;
    pauseReplay_pause=0;
    prior_world.level=0;
    priorSurface_render=(Surface_world){0};
    scenes_world[0].live=scenes_world[1].live=0;
    lastCell_mesh[0]=lastCell_mesh[1]=lastCell_mesh[2]=-1;
    activeZone_mesh=-1;
    compact_world=1;
    enum { page_match=Max_terrain+6144 };
    if(!nativeT_world)nativeT_world=MmAllocateContiguousMemoryEx(512*1024*2,0,X_gpu_MAX_PHYS,0,PAGE_READWRITE|PAGE_WRITECOMBINE);
    if(!nativeV_world)nativeV_world=MmAllocateContiguousMemoryEx(page_match*sizeof(Vertex_terrain),0,X_gpu_MAX_PHYS,0,PAGE_READWRITE|PAGE_WRITECOMBINE);
    int result=nativeT_world && nativeV_world?prepare_terrain(ram):-7;
    portalLevel_pause=0;
    if(result>0 && cache_terrain->count && *span_terrain(ram,0x800757d8,1)<13 && loadSkies_uncapped(ram))portalLevel_pause=*span_terrain(ram,0x8007596c,1);
    if(result<0){
        if(nativeT_world)MmFreeContiguousMemory(nativeT_world);
        if(nativeV_world)MmFreeContiguousMemory(nativeV_world);
        nativeT_world=NULL;nativeV_world=NULL;
        grid_actor.mesh=NULL;
        free(cache_terrain);cache_terrain=NULL;
        return result;
    }
    capacity_world=page_match;
    scratch_world=(cache_terrain->skyEnd+3)&~3u;
    return result;
}

#include "../renderer/receiver.h"
unsigned lift_sky(const Camera_motion *cam,int x,int y,int z){
    if(!cache_terrain)return 0;
    float p[3]={x,y,z},ray[3];
    for(int k=0;k<3;k++)ray[k]=p[k]-cam->eye[k];
    float d=(cam->rot[8]*ray[0]-cam->rot[6]*ray[1]-cam->rot[7]*ray[2])/4096.f;
    if(d<256)return 0;
    for(int k=0;k<3;k++)ray[k]/=d;
    int offset=receiver_sky(cache_terrain,p,ray);
    if(offset==999){telemetry_world[24]++;return 0;}
    telemetry_world[23]++;
    return offset<0?(unsigned)(-offset+3)/4:0;
}
