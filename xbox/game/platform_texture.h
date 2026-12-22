#ifndef XBOX_gpu_TEXTURE_H
#define XBOX_gpu_TEXTURE_H
#include <stdint.h>
#include "platform_capture.h"

/* Bounded live, frame-local PS1 palette/texture decoding. No guest writes. */
#define X_gpu_ATLAS_DIM 512u
/* Keep the 512-wide square configuration available for cross-version
 * comparisons. The live XBE and tall host fixtures use two stacked squares. */
#ifdef X_live_TALL
#define X_live_HEIGHT 1024u
#define X_gpu_MAX_PATCHES 512u
#define X_live_FORMAT 0x0a91062au
#else
#define X_live_HEIGHT 512u
#define X_gpu_MAX_PATCHES 320u
#define X_live_FORMAT 0x0991062au
#endif
struct X_gpu_TexFrame;
int x_live_texture_live(uint32_t packets,uint32_t *dst,struct X_gpu_TexFrame *out,uint8_t *skip);
#define X_gpu_NO_PATCH 0xffffu

typedef struct X_gpu_TexPatch {
    uint16_t tpage,clut,atlas_x,atlas_y;
    uint8_t u0,v0,u1,v1,valid,stp;
} X_gpu_TexPatch;
int opaque_live_sample(const X_gpu_TexPatch *p,float u,float v);
typedef struct X_gpu_TexFrame {
    X_gpu_TexPatch patch[X_gpu_MAX_PATCHES];
    uint16_t packet_patch[X_capture_MAX_RECORDS];
    uint16_t patches;
    uint32_t textured_packets,valid_packets,missing_patches,window_packets;
    uint32_t atlas_height,texels_decoded;
} X_gpu_TexFrame;

/* Called ONLY by UI thread at a cooperative VSync park.
 * dst is a 512-wide GPU-visible swizzled ARGB buffer.
 * xbox_vram_pixel accesses the CPU-side PS1 VRAM, NEVER the NV2A framebuffer.
 */
/* Enable reuse for one specific parked page build. */
void x_live_cache_page(unsigned page,uint64_t revision);
extern unsigned x_live_skyline; /* 0 shelf, 1 repacked, 2 no fit */

extern uint32_t retained_live,refilled_live,attempted_live;
extern uint32_t x_live_hits,x_live_saved;
/* 2 means capacity exhausted before any atlas writes. */
int x_live_texture_try(uint32_t packets,uint32_t *dst,X_gpu_TexFrame *out);
void xbox_gpu_texture_build(uint32_t packets, uint32_t *dst, X_gpu_TexFrame *out);
/* One checked patch lookup per packet. UV words still have independent
 * bounds checks. The two shared corners of a quad never read GPU memory. */
static inline const X_gpu_TexPatch *packet_patch_live(const X_gpu_TexFrame *frame,uint32_t packet){
    if(!frame || packet>=X_capture_MAX_RECORDS)return 0;
    unsigned id=frame->packet_patch[packet];
    if(id>=X_gpu_MAX_PATCHES || id>=frame->patches || !frame->patch[id].valid)return 0;
    return &frame->patch[id];
}
static inline int corner_live(const X_gpu_TexPatch *p,uint32_t word,float *u,float *v){
    unsigned x=word&255u,y=(word>>8)&255u;
    if(!p || x<p->u0 || x>p->u1 || y<p->v0 || y>p->v1)return 0;
    *u=((float)p->atlas_x+(float)(x-p->u0)+0.5f)/512.0f;
    *v=((float)p->atlas_y+(float)(y-p->v0)+0.5f)/X_live_HEIGHT;
    return 1;
}
int xbox_gpu_texture_uv(const X_gpu_TexFrame *frame, uint32_t packet,
                      uint32_t uvword, float *u, float *v);
uint32_t xbox_gpu_morton9(uint32_t x,uint32_t y);
#endif
