/* Xbox_gpu: LIVE captured GP0 -> NV2A with frame-local PS1 CLUT/texture atlas.
 * Adapted from hardware-tested Xbox_capture and Xbox_title paths. CPU rasterization remains
 * ENABLED; the guest worker is paused before the UI snapshots PS1 VRAM.
 * Double-buffer the GPU vertex AND GPU texture allocations. Only menu transitions read the idle framebuffer.
 * No GPU calls on the guest worker.
 */
#define X_native_MOTION 1
#include <hal/video.h>
#include "platform_trial.h"
#define X_live_LIVE_FILTER 1
extern unsigned filter_live;
extern int dbg_skip_live(unsigned,int,int);
#include <pbkit/pbkit.h>
#include <xboxkrnl/xboxkrnl.h>
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>
#include "platform_capture.h"
#include "platform_decode.h"
#include "platform_texture.h"
#include "platform_gpu.h"
#include "platform_defer.h"
#include "platform_light.h"
#include "../timing_gpu_profile.h"
int x_live_cache;
uint32_t x_live_bright;

#define MASK(m,v) ((((uint32_t)(v)) << (ffs(m)-1)) & (m))
#define X_gpu_MAX_PHYS 0x03ffb000u
#define X_gpu_MAX_DRAW 255u

#define X_sampler_TEXTURE_WRAP_REPEAT 0x00010101u

typedef struct {
    float position[2];
    /* RGB stays float through clipping. NV2A supplies the constant W=1. */
    float color[3];
    float uv[3];
} __attribute__((packed)) X_gpu_GpuVertex;
_Static_assert(sizeof(X_gpu_GpuVertex)==32 && __builtin_offsetof(X_gpu_GpuVertex,color)==8 &&
               __builtin_offsetof(X_gpu_GpuVertex,uv)==20,"XY RGB UVQ layout");
typedef struct {
    uint32_t first,end;
    uint8_t textured,blend;
} X_gpu_Run;
static X_gpu_GpuVertex *vertex_pages[2];
static uint32_t *texture_pages[2];
static X_gpu_TexFrame tex_frames[2];
static X_gpu_Run runs[2][X_capture_MAX_RECORDS];
static uint32_t run_counts[2];
static uint32_t active_page;
#include "platform_clip.inc"
#define X_launch_ACTORS
#define FUSE_pause
unsigned directFaces_pause,streamed_actor;
extern unsigned frozen_world;
extern uint16_t capturedZ_world[][4];
static inline float projectDepth_sky(unsigned z);
static unsigned target_dual,dualReady_dual;
static int dual_dual(const uint32_t *,X_gpu_GpuVertex *,const X_live_Viewport *,const float *,int,int,unsigned);
#include "platform_vertices.inc"
#include "platform_pages.inc"
#include "platform_vertex_break.inc"
static X_gpu_GpuVertex *active_vertices;
static uint32_t *texture;
static float viewport[4][4];
static Xbox_gpu_GpuStats stats;
static int initialized;

static int init_buffers(void){
    uint32_t i;
    if(initialized)return 1;
    if(stats.alloc_fail)return 0;
    for(i=0;i<2u;++i){
        vertex_pages[i]=(X_gpu_GpuVertex*)MmAllocateContiguousMemoryEx(
            (size_t)X_capture_MAX_VERTICES*sizeof(X_gpu_GpuVertex),0,X_gpu_MAX_PHYS,0,
            PAGE_READWRITE|PAGE_WRITECOMBINE);
        texture_pages[i]=(uint32_t*)MmAllocateContiguousMemoryEx(
            (size_t)X_gpu_ATLAS_DIM*X_live_HEIGHT*sizeof(uint32_t),
            0,X_gpu_MAX_PHYS,0,PAGE_READWRITE|PAGE_WRITECOMBINE);
        if(!vertex_pages[i]||!texture_pages[i]){
            stats.alloc_fail=1;return 0;
        }
    }
    memset(viewport,0,sizeof(viewport));
    viewport[0][0]=320.0f;
    viewport[1][1]=-240.0f;
    /* Constant transformed depth replaces the repeated vertex Z of 1. */
    viewport[3][2]=65536.0f;
    viewport[3][3]=1.0f;
    viewport[3][0]=320.0f;
    viewport[3][1]=240.0f;
    initialized=1;
    return 1;
}

extern uint32_t overlayBits_pause[512];
static unsigned hudVertex_pause[2],midHudVertex_pause[2];
static void append_run(uint32_t page,uint32_t first,uint32_t end,int textured,int blend){
    uint32_t n=run_counts[page];
    if(first>=end)return;
    if(first!=hudVertex_pause[page] && (blend<2 || !textured) && n && runs[page][n-1u].blend==(uint8_t)blend && runs[page][n-1u].textured==(uint8_t)textured &&
       runs[page][n-1u].end==first){
        runs[page][n-1u].end=end;
        return;
    }
    if(n<X_capture_MAX_RECORDS){
        runs[page][n].blend=(uint8_t)blend;
        runs[page][n].first=first;
        runs[page][n].end=end;
        runs[page][n].textured=(uint8_t)textured;
        run_counts[page]=n+1u;
    }
}

#include "../renderer/play.h"
unsigned worldUs_scene,slowUs_scene;
static int16_t shadowRotation_pause[9];
static unsigned applyHero_campaign(X_gpu_GpuVertex *);
#include "platform_motion.inc"
unsigned filmMoved_render[2];
#include "../renderer/dual.inc"
#define WATER_pause
static void refresh_pause(const uint8_t *);
unsigned tileCycles_pause;
#include "actors.inc"
#include "../renderer/backdrop.inc"
#include "../renderer/conform.inc"
#include "../shadows/shadow.inc"

int nativeStrip_pause(const uint32_t *r){
    return readyGray_pause && (readyGray_pause==2 || gray_pause) && backdrop_pause(r);
}
unsigned shadowStats_pause[2];
Order_pause order_pause;
static int x_live_batch(uint32_t packet_count){
    X_capture_Vertex decoded[6];
    X_live_Viewport view_scale={0};
    X_capture_DecodeStats ds={0,0,0,0,0,0};
    uint32_t i,k,vertices=0u,page=active_page^1u;
    DWORD t;
    stats.clipped=stats.in_span=stats.out_span=stats.clip_fallback=0;
    stats.additive=stats.fade_count=stats.fade_rgb=0;
    if((!packet_count && !frozen_world)||!init_buffers())return 0;
    if(!acquire_live(page)){stats.ready=0;return 0;}
    midHudVertex_pause[page]=hudVertex_pause[page]=~0u;
    menuPage_pause[page]=0;
    cleanPage_pause[page]=cleanFrame_pause && frozen_world;
    gameplayPage_pause[page]=frozen_world && !cleanFrame_pause && !precision_live.motion.pose.state;
    static unsigned priorPause;
    if(priorPause!=x_live.pause_snapshots){
        priorPause=x_live.pause_snapshots;
        pauses_pause[3]++;pauseStrips_pause=pauseStripMask_pause=0;
        if(!savedLevel_pause)readyGray_pause=0;
    }
#ifdef X_native_MOTION
    if(endpoint_page_native==page)endpoint_page_native=2;
#endif
    beginHero_campaign();
    if(!packet_count){
        // This page still carries camera, terrain animation and portal data.
        // No placeholder geometry or old actor draws are submitted.
        stats=(Xbox_gpu_GpuStats){.frames=stats.frames,.ready=1,.batches=1};
        run_counts[page]=0;
        scene_world(page,&view_scale);
        active_page=page;
        finish_motion();
        return 1;
    }
    if(packet_count>X_capture_MAX_RECORDS)packet_count=X_capture_MAX_RECORDS;
    /* This reads ONLY CPU-side PS1 VRAM at a guest VSync pause. Never pb_back_buffer. */
    t=GetTickCount();
    uint64_t start=xbox_timing_read_tsc();
    if(x_live_cache)x_live_cache_page(page,x_live_revision);
    x_live_bright=0;
    static uint8_t skip[(X_capture_MAX_RECORDS+7)/8];
#ifdef X_live_SUBPIXEL
    memset(live_tour,0,sizeof live_tour);
#endif
    extern int texture_page_tour(unsigned,uint32_t *,X_gpu_TexFrame *,uint8_t *,unsigned);
    order_pause.count=order_pause.next=order_pause.normal=0;
    int result=texture_page_tour(packet_count,texture_pages[page],&tex_frames[page],skip,page);
    stats.culled=stats.layers=stats.covered=0;
    stats.batches=1;
    stats.opaque_hits=0;
    stats.hidden_vertices=0;
    stats.alternate=x_live_skyline==4;
    stats.probes=0; /* Retire the visibility survey, keep conservative clipping. */
    stats.atlas_cycles=(uint32_t)(xbox_timing_read_tsc()-start);
    stats.atlas_ms=(uint32_t)(GetTickCount()-t);
    if(result!=1){stats.ready=0;return result;}
    t=GetTickCount();
    start=xbox_timing_read_tsc();
    run_counts[page]=0;
#ifdef X_resident_RESIDENT
    RecordSpan_resident span=resident_resident(packet_count);
#endif
    // Stable partition before building BOTH draw lists. Only shadow packets
    // move. Keep every texture patch and culling index in original order.
    shadowStats_pause[0]+=order_pause.count;
    floorCamera_pause.fx=0;
    unsigned ordinal=0;
    for(;ordinal<packet_count;++ordinal){
        i=order_pause.count?packetIndex_pause(&order_pause,ordinal):ordinal;
        uint32_t n,first=vertices;
        int textured=0;
#ifdef X_resident_RESIDENT
        const uint32_t *raw=span?span[i]:x_live_record(i);
        /* Warm only the next checked records on the CPU side. The
         * three lines cover the opcode and all payload words. */
#if defined(__i386__) && defined(__SSE__)
        if(span && i+3<packet_count){
            __builtin_prefetch(span[i+3]+4,0,1);
            __builtin_prefetch(span[i+3]+20,0,1);
            __builtin_prefetch(span[i+3]+28,0,1);
        }
#endif
#else
        const uint32_t *raw=x_live_record(i);
#endif
        if(!raw)break;
        if(frozen_world && hudVertex_pause[page]==~0u && raw[0]<16384 &&
           (overlayBits_pause[raw[0]>>5]&(1u<<(raw[0]&31)))){
            hudVertex_pause[page]=vertices;
            if(mid_motion.build)midHudVertex_pause[page]=mid_motion.vertices;
        }
        if(skip[i>>3]&(1u<<(i&7))){++stats.culled;continue;}
#ifdef X_live_SUBPIXEL
        if(resolve_tour[i])resolve_precision(raw);
#endif
        X_gpu_GpuVertex input[6];
        unsigned crossing=0;
        const X_gpu_TexPatch *patch=(raw[5]&4u)?packet_patch_live(&tex_frames[page],i):NULL;
        unsigned submitted=vertices;
#ifdef X_live_KEEP_OFFSCREEN
        submitted=0;
#endif
        X_gpu_GpuVertex *direct_actor=NULL;
        target_dual=page;
        dualReady_dual=mid_motion.build && packet_count<=MID_R_motion && vertices+30<=MID_V_motion &&
                     mid_motion.vertices+30<=X_capture_MAX_VERTICES-MID_V_motion;
        if((raw[5]==0x30 || raw[5]==0x20) && (!mid_motion.build || dualReady_dual) && !isShadow_pause(raw[0]) && !heroDecal_pause(raw[0]))
            direct_actor=vertex_pages[page]+vertices;
        n=batch_project(raw,input,X_capture_MAX_VERTICES-vertices,patch,&view_scale,&crossing,submitted,direct_actor);
        unsigned streamed=crossing&64;
        crossing&=~64u;
        unsigned fused_pause=crossing&32;
        crossing&=~32u;
        if(crossing==16){
            stats.hidden_vertices+=n;
            ++stats.culled;
            continue;
        }
        int paired=n==6;
#ifdef X_native_MOTION
        int canonical=n!=0;
#endif
        if(n){
            textured=!!(raw[5]&4u);
            ++ds.accepted;ds.emitted+=n;
        }else{
            /* Lines, flat polygons, fades and all exceptional inputs keep
             * the original decoder and its precise failure accounting. */
            n=decode_batch_live(raw,decoded,X_capture_MAX_VERTICES-vertices,&ds,&view_scale);
            if(!n){
                if(vertices>=X_capture_MAX_VERTICES){ds.overflow++;break;}
                continue;
            }
            if(raw[5]==0x36u||raw[5]==0x34u||raw[5]==0x3cu||raw[5]==0x3eu)
                textured=tex_frames[page].packet_patch[i]!=X_gpu_NO_PATCH;
            if(textured || (n==6 && nativeStrip_pause(raw)))for(k=0;k<n;k++)
                crossing|=outcode_live(decoded[k].position[0],decoded[k].position[1]);
            for(k=0;k<n;++k){
                X_gpu_GpuVertex *dst=input+k;
                float u=0,v=0;
                block_resident(dst->position,decoded[k].position,sizeof dst->position);
                block_resident(dst->color,decoded[k].color,sizeof dst->color);
#ifdef X_live_SUBPIXEL
                /* Flat portal triangles take the scalar decoder. Apply
                 * the same centred eighths used for Gouraud corners. */
                if(raw[5]==0x20 && k<3 && captured_layer_live(raw[0])==SKY_motion){
                    unsigned q=precision_live.captured[raw[0]][k]&1023u;
                    if(q){
                        dst->position[0]+=((int)(q&31)-16)*(view_scale.sx/1280.f);
                        dst->position[1]-=((int)(q>>5)-16)*(view_scale.sy/960.f);
                    }
                }
#endif
                if(textured){
                    static const uint8_t q[6]={0,1,2,1,2,3};
                    if(!corner_live(patch,raw[22u+3u*q[k]],&u,&v))textured=0;
                    for(unsigned c=0;c<3;c++)dst->color[c]=x_live_channel(dst->color[c]);
                }
                dst->uv[0]=u;dst->uv[1]=v;dst->uv[2]=0;
            }
        }
#ifdef X_live_REFERENCE_BATCH
        if(!enable_clip_live)crossing=0;
#endif
        /* Invalid texture mapping degrades to colour-only; never draw with
           enabled texturing and missing UVs. */
        if(n==6 && backdrop_pause(raw)){
            pauses_pause[4]++;
            menuPage_pause[page]=1;
            if(readyGray_pause && (readyGray_pause==2 || gray_pause)){
                // Linear ARGB1555 textures use texel coordinates. The four menu
                // strips sample adjoining regions of the same frozen frame.
                textured=3;
                for(unsigned j=0;j<(paired?4:6);j++){
                    X_gpu_GpuVertex *v=input+j;
                    v->uv[0]=(1.f+v->position[0])*320.f;
                    v->uv[1]=(1.f-v->position[1])*240.f;
                    v->uv[2]=0;
                    // Material 3 has no automatic 2x combiner. Apply the
                    // original polygon modulation directly (128 is unity).
                    tint_pause(v->color,raw[20]);
                }
                pauses_pause[1]++;
                unsigned stripBit=1u<<((raw[25]>>16)&3);
                if(!(pauseStripMask_pause&stripBit))pauseStrips_pause++;
                pauseStripMask_pause|=stripBit;
            }else pauses_pause[2]++;
        }
        int blend=raw[5]==0x2au;
        if(blend && raw[19]==1u){blend=3;++stats.additive;}
        else if(blend){++stats.fade_count;stats.fade_rgb=raw[20]&0xffffffu;}
        if(raw[5]==0x36u||raw[5]==0x3eu){
            if(!textured){++ds.invalid;continue;}
            blend=2+((raw[25]>>21)&3u);
        }
        if(raw[5]==0x32u || raw[5]==0x3au)blend=2+raw[19];
#ifdef X_native_MOTION
        if(fused_pause){modelPackets_world++;withDepth_world++;directFaces_pause++;}
        if(frozen_world && (fused_pause || depthGame_world(raw,input,n,paired))){
            // Partition visible model packets by the first constraint on direct submission.
            actorPaths_sky[!canonical?3:crossing?2:blend?1:0]++;
        }
        if(frozen_world && n==3 && (isShadow_pause(raw[0]) || heroDecal_pause(raw[0]))){
            if(heroDecal_pause(raw[0]))prepareHero_campaign(raw[0],input,&view_scale);
            conform_pause(raw[0],input,&view_scale);
            for(unsigned j=0;j<3;j++)crossing|=outcode_live(input[j].position[0],input[j].position[1]);
        }
        unsigned original_count_native=n;
#endif
        if(streamed){++streamed_actor;}else if(crossing){
            /* Reserve six vertices per remaining packet before expansion. */
            unsigned room=X_capture_MAX_VERTICES-vertices-6u*(packet_count-ordinal-1u);
            if(paired)expand_live(input);
            n=clipped_live(&vertex_pages[page][vertices],input,n,room,&stats);
        }else{
            X_gpu_GpuVertex *dst=&vertex_pages[page][vertices];
            stream_triangle_live(dst,input);
            if(n==6)stream_triangle_live(dst+3,input+(paired?1:3));
        }
#ifdef X_native_MOTION
        if(mid_motion.build && !streamed){
            /* expand_live laid out 012,123. Recover the fourth input before
             * independently applying midpoint motion and clipping. */
            if(paired && crossing)block_resident(input+3,input+5,sizeof *input);
            mesh_motion(page,raw,input,original_count_native,paired,crossing,textured,blend,
                    &view_scale,first,packet_count,canonical);
        }
#endif
#ifdef X_live_LIVE_FILTER
        if(!filter_live || !dbg_skip_live(raw[0],textured,blend))
#endif
            append_run(page,first,first+n,textured,blend);
        vertices+=n;
    }
    i=ordinal;
    stats.packets=i;
    stats.vertices=vertices;
    stats.unsupported=ds.unsupported;
    stats.invalid=ds.invalid;
    stats.alpha_skipped=ds.alpha_skipped;
    stats.overflow=ds.overflow + (packet_count-i);
    stats.atlas_height=tex_frames[page].atlas_height;
    stats.textured_packets=tex_frames[page].textured_packets;
    stats.valid_textured=tex_frames[page].valid_packets;
    stats.missing_textures=tex_frames[page].missing_patches;
    stats.patches=tex_frames[page].patches;
    stats.texture_window_packets=tex_frames[page].window_packets;
    stats.decode_cycles=(uint32_t)(xbox_timing_read_tsc()-start);
    stats.decode_ms=(uint32_t)(GetTickCount()-t);
    stats.runs=run_counts[page];
    __asm__ __volatile__("sfence" ::: "memory");
    if(!vertices && !frozen_world){stats.ready=0;return 0;}
    scene_world(page,&view_scale);
    active_page=page;
    stats.ready=1;
#ifdef X_native_MOTION
    finish_motion();
#endif
    return 1;
}
static void upload_vertex_shader(int textured) {
    uint32_t *p;unsigned i;
    static const uint32_t color_vs[]={
#include "vs.inl"
    };
    static const uint32_t tex_vs[]={
#include "tex_vs.inl"
    };
    static const uint32_t actor_vs[]={
#include "actor.inl"
    };
    static const uint32_t native_vs[]={
#include "native.inl"
    };
    _Static_assert(sizeof native_vs<=256,"native shader size");
    const uint32_t *program=textured?tex_vs:color_vs;
    unsigned words=textured?(unsigned)(sizeof(tex_vs)/sizeof(uint32_t)):
                            (unsigned)(sizeof(color_vs)/sizeof(uint32_t));
    p=pb_begin();
    if(textured==3){program=actor_vs;words=sizeof actor_vs/4;}
    if(textured==2){program=native_vs;words=sizeof native_vs/4;}
    p=pb_push1(p,NV097_SET_TRANSFORM_PROGRAM_START,0);
    p=pb_push1(p,NV097_SET_TRANSFORM_EXECUTION_MODE,
        MASK(NV097_SET_TRANSFORM_EXECUTION_MODE_MODE,
             NV097_SET_TRANSFORM_EXECUTION_MODE_MODE_PROGRAM)|
        MASK(NV097_SET_TRANSFORM_EXECUTION_MODE_RANGE_MODE,
             NV097_SET_TRANSFORM_EXECUTION_MODE_RANGE_MODE_PRIV));
    p=pb_push1(p,NV097_SET_TRANSFORM_PROGRAM_CXT_WRITE_EN,0);
    /* Preserve one NV097 method per instruction. Both complete programs
       fit in 88 dwords, including the four setup methods. */
    _Static_assert(sizeof color_vs%16==0 && sizeof color_vs<=256,"color VS size");
    _Static_assert(sizeof tex_vs%16==0 && sizeof tex_vs<=256,"texture VS size");
    p=pb_push1(p,NV097_SET_TRANSFORM_PROGRAM_LOAD,0);
    for(i=0;i<words/4u;++i){
        pb_push(p++,NV097_SET_TRANSFORM_PROGRAM,4);
        memcpy(p,&program[i*4u],sizeof(uint32_t)*4u);p+=4;
    }
    pb_end(p);
}

int x_live_point=1; /* UI only. Locked from scene search through export. */
static void setupAtlas_world(int compact) {
    uint32_t *p=pb_begin();
    {
        p=pb_push2(p,NV20_TCL_PRIMITIVE_3D_TX_OFFSET(0),
            ((uint32_t)(uintptr_t)texture)&0x03ffffffu,
            compact?((X_live_FORMAT&~0xff00u)|(NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A1R5G5B5<<8)):X_live_FORMAT);
        p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_DEPTH_UNIT(0),1u);
        p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_NPOT_PITCH(0),X_gpu_ATLAS_DIM*(compact?2u:4u)<<16);
        p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_NPOT_SIZE(0),
            (X_gpu_ATLAS_DIM<<16)|X_live_HEIGHT);
        p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_WRAP(0),X_sampler_TEXTURE_WRAP_REPEAT);
        p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_FILTER(0),x_live_point?0x01014000u:0x04074000u);
        p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_ENABLE(0),0x0003ffc0u);
    }
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_ENABLE(1),0x0003ffc0u);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_ENABLE(2),0x0003ffc0u);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_ENABLE(3),0x0003ffc0u);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_WRAP(1),X_sampler_TEXTURE_WRAP_REPEAT);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_WRAP(2),X_sampler_TEXTURE_WRAP_REPEAT);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_WRAP(3),X_sampler_TEXTURE_WRAP_REPEAT);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_FILTER(1),0x02022000u);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_FILTER(2),0x02022000u);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_FILTER(3),0x02022000u);
    pb_end(p);
}

static void setup_texture_live(void){setupAtlas_world(0);}
#include "platform_submit.inc"
/* Only these small, bounded command writers participate in batching. */
#define pb_begin() begin_words_live()
#define pb_end(p) end_block_live(p)
/* Stage address, format and sampling remain fixed across material changes.
 * The two-pass blend path restores its temporary filter before returning. */
static void texture_stage(int on){
    pb_end(pb_push1(pb_begin(),NV20_TCL_PRIMITIVE_3D_TX_ENABLE(0),
                    on?0x4003ffc0u:0x0003ffc0u));
}

/* PS1 palette value 0000h is transparent. The predecoded atlas stores
 * alpha=0 for it, but a pixel shader alone does not discard framebuffer writes.
 * Reject only zero alpha. Opaque black (0x8000) keeps its coverage. */
static void set_cutout(int enabled){
    uint32_t *p=pb_begin();
    p=pb_push1(p,NV097_SET_ALPHA_TEST_ENABLE,enabled?1u:0u);
    if(enabled){
        p=pb_push1(p,NV097_SET_ALPHA_FUNC,0x0204u); /* GL_GREATER */
        p=pb_push1(p,NV097_SET_ALPHA_REF,0u);
    }
    pb_end(p);
}

static void upload_pixel_shader(int mode){
    uint32_t *p=pb_begin();
    if(mode==0){
        p=pb_push1(p,NV097_SET_SHADER_OTHER_STAGE_INPUT,0);
        p=pb_push1(p,NV097_SET_SHADER_STAGE_PROGRAM,
            MASK(NV097_SET_SHADER_STAGE_PROGRAM_STAGE0,NV097_SET_SHADER_STAGE_PROGRAM_STAGE0_PROGRAM_NONE)|
            MASK(NV097_SET_SHADER_STAGE_PROGRAM_STAGE1,NV097_SET_SHADER_STAGE_PROGRAM_STAGE1_PROGRAM_NONE)|
            MASK(NV097_SET_SHADER_STAGE_PROGRAM_STAGE2,NV097_SET_SHADER_STAGE_PROGRAM_STAGE2_PROGRAM_NONE)|
            MASK(NV097_SET_SHADER_STAGE_PROGRAM_STAGE3,NV097_SET_SHADER_STAGE_PROGRAM_STAGE3_PROGRAM_NONE));
#include "ps.inl"
    } else{
#include "tex_ps.inl"
        /* Material 2 already contains final RGB24, including the guest fade. */
        if(mode==1){
            p=pb_push1(p,NV097_SET_COMBINER_COLOR_OCW,
                MASK(NV097_SET_COMBINER_COLOR_OCW_AB_DST,4)|
                MASK(NV097_SET_COMBINER_COLOR_OCW_OP,NV097_SET_COMBINER_COLOR_OCW_OP_SHIFTLEFTBY1));
        }
    }
    pb_end(p);
}

static void attrib(unsigned idx,unsigned size,const void *data){
    uint32_t *p=pb_begin();
    uint32_t format=MASK(NV097_SET_VERTEX_DATA_ARRAY_FORMAT_TYPE,
                        NV097_SET_VERTEX_DATA_ARRAY_FORMAT_TYPE_F)|
                    MASK(NV097_SET_VERTEX_DATA_ARRAY_FORMAT_SIZE,size)|
                    MASK(NV097_SET_VERTEX_DATA_ARRAY_FORMAT_STRIDE,sizeof(X_gpu_GpuVertex));
    p=pb_push1(p,NV097_SET_VERTEX_DATA_ARRAY_FORMAT+idx*4u,format);
    p=pb_push1(p,NV097_SET_VERTEX_DATA_ARRAY_OFFSET+idx*4u,
               (uint32_t)(uintptr_t)data&0x03ffffffu);
    pb_end(p);
}

/* Submit contiguous triangle-array slices; each slice stays within 255 vertices,
 * preserving the triangle boundary and the original GP0 ordering. */
static unsigned draw_local_window(unsigned first,unsigned end){
    uint32_t *p;
    unsigned arrays=0u;
    if(first>=end)return 0u;
    p=pb_begin();
    p=pb_push1(p,NV097_SET_BEGIN_END,NV097_SET_BEGIN_END_OP_TRIANGLES);
    while(first<end){
        unsigned n=end-first;
        if(n>X_gpu_MAX_DRAW)n=X_gpu_MAX_DRAW;
        p=pb_push1(p,0x40000000u|NV097_DRAW_ARRAYS,
            MASK(NV097_DRAW_ARRAYS_COUNT,n-1u)|
            MASK(NV097_DRAW_ARRAYS_START_INDEX,first));
        first+=n;
        ++arrays;
        if(first<end && arrays%15u==0){
            p=pb_push1(p,NV097_SET_BEGIN_END,NV097_SET_BEGIN_END_OP_END);
            pb_end(p);
            p=pb_begin();
            p=pb_push1(p,NV097_SET_BEGIN_END,NV097_SET_BEGIN_END_OP_TRIANGLES);
        }
    }
    p=pb_push1(p,NV097_SET_BEGIN_END,NV097_SET_BEGIN_END_OP_END);
    pb_end(p);
    return arrays;
}


#include "../blend_blend.inc"
#include "platform_blend.inc"
#include "platform_pair.inc"
#include "../window/window.inc"
#undef pb_end
#undef pb_begin
uint32_t submit_cycles_live;
unsigned cinemaDraws_render[4],skyFrames_render;
unsigned submitted_match,levelDraw_match,triangles_match;
extern unsigned drawn_camera;
static unsigned continuation_world,skyOnly_travel,skyFade_travel,skyTint_travel;
unsigned creditMask_travel,travelDraws_travel[2],travelMid_travel[2];
unsigned submittedMenu_pause;
unsigned pauseCopyMs_pause,pauseCopyCount_pause;
#include "../renderer/gpu_pause.inc"
static void saveGameplay_pause(unsigned level){
    DWORD beginCopy_pause=GetTickCount();
    // Updating the picture must not extend the pending pause indefinitely.
    unsigned first=armPause_pause || !savedLevel_pause;
    pauseReason_pause=2;
    flush_words_live();
    if(!gpuPause_pause())captureBackdrop_pause();
    pauseCopyMs_pause+=GetTickCount()-beginCopy_pause;
    pauseCopyCount_pause++;
    armPause_pause=0;
    if(readyGray_pause){
        savedLevel_pause=level;
        if(first)savedTick_pause=GetTickCount();
        pauseReason_pause=4;
    }
}
static int pendingFrame_pause(unsigned level){
    return savedLevel_pause && savedLevel_pause==level && readyGray_pause &&
           (DWORD)(GetTickCount()-savedTick_pause)<=500u;
}
unsigned savedPauseLevel_pause(void){
    return pendingFrame_pause(savedLevel_pause)?savedLevel_pause:0;
}
void enterSavedPause_pause(void){
    savedLevel_pause=armPause_pause=pauseReason_pause=0;
    pauseReplay_pause=readyGray_pause==2?4:3;
    pauses_pause[3]++;
    pauseStripMask_pause=pauseStrips_pause=0;
}
// On fallback the guest still runs its menu setup and original VRAM conversion. Keep the
// last front buffer visible instead of submitting its replacement world draw.
int holdCapture_pause(void){
    if(active_page>=2 || !cleanPage_pause[active_page] || !readyGray_pause || !savedLevel_pause)return 0;
    if(!pendingFrame_pause(scenes_world[active_page].level_match)){
        pauseReason_pause=5;
        savedLevel_pause=0;
        return 0;
    }
    pauseReason_pause=0;
    savedLevel_pause=0;
    armPause_pause=0;
    pauseReplay_pause=2;
    return 1;
}
static int render_motion(int midpoint,int extra){
    uint64_t submit_begin_live=xbox_timing_read_tsc();
    uint32_t *p,i,arrays=0u;
    int prev_material=-1;
    DWORD started=GetTickCount();
    unsigned draw_page_native=extra?endpoint_page_native:active_page;
    if(draw_page_native>=2 || !initialized||!stats.ready||(!stats.vertices && !scenes_world[draw_page_native].live)||stats.vertices%3u)return 0;
    const Game_world *game=&scenes_world[draw_page_native];
    submittedMenu_pause=menuPage_pause[draw_page_native];
    unsigned hudStart_pause=midpoint?midHudVertex_pause[draw_page_native]:hudVertex_pause[draw_page_native];
    int take_pause=(armPause_pause || pendingFrame_pause(game->level_match)) &&
        !continuation_world && game->live &&
        gameplayPage_pause[draw_page_native] && !menuPage_pause[draw_page_native];
    live_world=game->live;
    if(game->live && !continuation_world){
        if(!menuPage_pause[draw_page_native] && !cleanPage_pause[draw_page_native]){
            // Keep the request alive until menu entry. Both presentation
            // paths replace its pixels at their own pre-HUD boundary.
            if(!pendingFrame_pause(game->level_match))
                savedLevel_pause=0;
            if(!savedLevel_pause){
                readyGray_pause=0;
                if(gray_pause && !take_pause)releaseBackdrop_pause();
            }
        }
        sampleDraw_world=midpoint?&game->between:&game->current;
        surfaceDraw_world=midpoint?&game->halfSurface:&game->surface;
        uint64_t begin_scene=xbox_timing_read_tsc();
        const Camera_model *worldView=midpoint?&game->half:&game->end;
        if(cleanPage_pause[draw_page_native] && !midpoint)
            worldView=pauseWorld_pause(game->level_match,worldView,&surfaceDraw_world);
        portalFirst_pause=cleanPage_pause[draw_page_native] && !midpoint;
        skyOnly_travel=game->level_match>=512;
        skyFade_travel=midpoint?game->halfFade_travel:game->fade_travel;
        skyTint_travel=game->color_travel;
        drawWorld_model(worldView);
        if(skyOnly_travel && drawn_camera){
            unsigned kind=game->level_match==524;
            travelDraws_travel[kind]++;
            if(midpoint)travelMid_travel[kind]++;
        }
        if(game->level_match-261u<20 && drawn_camera)creditMask_travel|=1u<<(game->level_match-261);
        skyOnly_travel=skyTint_travel=skyFade_travel=0;
        portalFirst_pause=0;
        if(!cleanPage_pause[draw_page_native] && !menuPage_pause[draw_page_native])
            if(game->level_match<256)rememberWorld_pause(game->level_match,worldView,surfaceDraw_world);
        unsigned us_scene=(unsigned)(xbox_timing_read_tsc()-begin_scene)/733;
        worldUs_scene+=us_scene;if(us_scene>slowUs_scene)slowUs_scene=us_scene;
        sampleDraw_world=NULL;surfaceDraw_world=NULL;
        submitted_match=game->capture_match;
        levelDraw_match=game->level_match;
        if(levelDraw_match-256u<4 && drawn_camera)cinemaDraws_render[levelDraw_match-256]++;
        triangles_match=drawn_camera;
        terrainFrames_world++;halfFrames_world+=!!midpoint;
    }
    if(game->live){
        p=pb_begin();
        p=pb_push1(p,NV097_SET_CONTROL0,0x00100001);
        p=pb_push1(p,NV097_SET_DEPTH_TEST_ENABLE,1);
        p=pb_push1(p,NV097_SET_DEPTH_MASK,0);
        pb_end(p);
    }
    active_vertices=vertex_pages[draw_page_native]+(midpoint?MID_V_motion:0);
    texture=texture_pages[draw_page_native];
    p=pb_begin();p=pb_push1(p,NV097_SET_CULL_FACE_ENABLE,0u);pb_end(p);
    setup_texture_live();
    /* Position and color instructions are identical. Attribute 9 is
     * always bound, and the color pixel program ignores the extra UV. */
    upload_vertex_shader(game->live?3:1);
    p=pb_begin();p=pb_push1(p,NV097_SET_TRANSFORM_CONSTANT_LOAD,96);
    pb_push(p++,NV097_SET_TRANSFORM_CONSTANT,game->live?20:16);
    memcpy(p,viewport,sizeof(viewport));p+=16;
    if(game->live){*p++=0;*p++=0x3f800000;*p++=0;*p++=0;}
    pb_end(p);
    p=pb_begin();pb_push(p++,NV097_SET_VERTEX_DATA_ARRAY_FORMAT,16);
    for(i=0u;i<16u;++i)*(p++)=NV097_SET_VERTEX_DATA_ARRAY_FORMAT_TYPE_F;
    pb_end(p);
    bound_window=~0u;
    page_window=draw_page_native;
    select_window(0);
    const X_gpu_Run *list=runs[draw_page_native]+(midpoint?MID_R_motion:0);
    unsigned count=midpoint?mid_motion.count:run_counts[draw_page_native];
    for(i=0;i<count;++i){
        const X_gpu_Run *r=list+i;
        if(take_pause && r->first>=hudStart_pause){
            saveGameplay_pause(game->level_match);
            if(readyGray_pause==2)prev_material=-1;
            take_pause=0;
        }
        int mat=r->textured;
        if(r->first>=r->end)continue;
        if(r->end>(midpoint?MID_V_motion:X_capture_MAX_VERTICES) || r->first%3 || r->end%3)return 0;
        if(mat!=prev_material){
            if(mat==3 || prev_material==3){
                // Restore every changed sampler register before drawing text.
                flush_words_live();
                setup_texture_live();
                if(mat==3){
                    if(readyGray_pause==2)
                        linearPause_pause(pb_extra_buffer(0),2560,NV097_SET_TEXTURE_FORMAT_COLOR_LU_IMAGE_X8R8G8B8);
                    else if(gray_pause)
                        linearPause_pause(gray_pause,1280,NV097_SET_TEXTURE_FORMAT_COLOR_LU_IMAGE_A1R5G5B5);
                    else return 0;
                }
            }
            ++cost_live.materials;
            texture_stage(mat!=0);
            set_cutout(mat!=0);
            upload_pixel_shader(mat);
            prev_material=mat;
        }
        if(r->blend>=2 && !mat){
            x_live_untextured(r->blend-2);
            arrays+=draw_range(r->first,r->end);
            x_live_restore();
            continue;
        }
        if(r->blend>=2){
            /* Finish both passes before the next triangle can touch these pixels. */
            if(pair_live(r->first,r->end,r->blend-2)){
                ++cost_live.pairs;
                arrays+=2;
                x_live_restore();
                continue;
            }
            x_live_pass(r->blend-2,0);
            arrays+=draw_range(r->first,r->end);
            x_live_pass(r->blend-2,1);
            arrays+=draw_range(r->first,r->end);
            x_live_restore();
            continue;
        }
        if(r->blend)x_blend_blend(1);
        arrays+=draw_range(r->first,r->end);
        if(r->blend)x_blend_blend(0);
    }
    if(take_pause)saveGameplay_pause(game->level_match);
    /* The HUD and subsequent pbkit draws must start with alpha testing off. */
    if(prev_material>0)set_cutout(0);
    flush_words_live();
    if(game->live){
        p=pb_begin();
        p=pb_push1(p,NV097_SET_DEPTH_MASK,1);
        p=pb_push1(p,NV097_SET_DEPTH_TEST_ENABLE,0);
        p=pb_push1(p,NV097_SET_CONTROL0,0x00110001);
        pb_end(p);
    }
    if(game->live && cleanPage_pause[draw_page_native] && !midpoint && !continuation_world){
        // Split batches can submit before the main loop gets to holdCapture_pause.
        if(pendingFrame_pause(game->level_match)){
            savedLevel_pause=0;
            pauseReplay_pause=2;
            pauseReason_pause=0;
        }else captureBackdrop_pause();
    }
    if(!extra){
        stats.arrays=arrays;
        stats.submit_ms=(uint32_t)(GetTickCount()-started);
        ++stats.frames;
    }
    submit_cycles_live+=(uint32_t)(xbox_timing_read_tsc()-submit_begin_live);
    return 1;
}
int xbox_gpu_gpu_render(void){return render_motion(0,0);}
int midpoint_render_motion(void){
    if(!ready_motion() || !render_motion(1,0))return 0;
    endpoint_page_native=active_page;
    return 1;
}
int endpoint_render_motion(void){
    int ok=endpoint_page_native<2 && render_motion(0,1);
    endpoint_page_native=2;
    return ok;
}
#include "platform_stream.inc"
Xbox_gpu_GpuStats xbox_gpu_gpu_stats(void){return stats;}

#include "platform_logo.h"
/* Reuse the alternating atlas pages before the first polygon frame.
 * No cache entries exist until x_live_cache is enabled at TITLE start. */
int x_live_present_logo(void){
    if(!init_buffers())return 0;
    unsigned page=active_page^1u;
    if(!acquire_live(page))return 0;
    endpoint_page_native=2;
    float extent=requested_live?512.f/684.f:1.f;
    x_live_swizzle(x_live_logo_source(),texture_pages[page]);
    static const unsigned corners[6]={0,1,2,1,2,3};
    for(unsigned i=0;i<6;i++){
        unsigned c=corners[i];
        vertex_pages[page][i]=(X_gpu_GpuVertex){
            {(c&1)?extent:-extent,(c&2)?-1.f:1.f},
            {1.f,1.f,1.f},{(c&1)?1.f:0.f,(c&2)?240.f/X_live_HEIGHT:0.f,0.f}};
    }
    run_counts[page]=0;
    append_run(page,0,6,2,0);
    __asm__ __volatile__("sfence" ::: "memory");
    active_page=page;
    stats.vertices=6;stats.ready=1;
    int ok=xbox_gpu_gpu_render();
    stats.vertices=stats.ready=0;
    return ok;
}
#include "view.inc"

#ifdef CD_FILM_disc
#include "../soundtrack/gpu.inc"
#endif
