#include "platform_dirty.h"
#include "platform_defer.h"
/* Open-Spyro Xbox_vram: real CPU-side VRAM transfers.
 *
 * The PS1 has 1024x512 16-bit VRAM. This module backs it with exactly 1 MiB
 * of static Xbox RAM and implements ClearImage / LoadImage / StoreImage /
 * MoveImage, using the genuine open-spyro env import signatures.
 *
 * It is a VRAM backend, NOT an NV2A rasterizer or presented framebuffer.
 * Deliberately reject bad rectangles rather than writing out of bounds.
 * The imports below are compiled in the same translation unit as other
 * xboxXX_imports.c sources; all private identifiers use the vram14_ prefix.
 */
#include "vram_vram.h"
#include <stdint.h>
#include <string.h>
#ifndef XBOX_vram_HOST_TEST
#include "memory_memory_adapter.h"
#include "wasm-rt.h"
#else
/* Host tests replace guest translation and trap, without Xbox dependencies. */
struct w2c_env { int unused; };
extern uint8_t *xbox_memory_guest_checked(uint64_t addr, uint64_t n);
extern void xbox_vram_test_trap(void);
#endif

#include "platform_storage.inc"
static uint16_t vram14_pixels[XBOX_vram_VRAM_WIDTH * XBOX_vram_VRAM_HEIGHT];
#include "platform_logo.h"
uint32_t x_live_uploads;
const uint16_t *x_live_logo_source(void){return vram14_pixels;}
static uint32_t vram14_clears, vram14_loads, vram14_stores, vram14_moves;
static uint32_t vram14_bad, vram14_x, vram14_y, vram14_w, vram14_h;
static uint32_t vram14_rgb555, vram14_last_pixels;

void xbox_vram_vram_reset(void) {
    x_live_finish();
    invalidate_live(++x_live_revision);
    memset(vram14_pixels, 0, sizeof(vram14_pixels));
    x_live_uploads=0;
    vram14_clears = vram14_loads = vram14_stores = vram14_moves = 0;
    vram14_bad = vram14_x = vram14_y = vram14_w = vram14_h = 0;
    vram14_rgb555 = vram14_last_pixels = 0;
}
uint32_t xbox_vram_clear_calls(void) { return vram14_clears; }
uint32_t xbox_vram_load_calls(void) { return vram14_loads; }
uint32_t xbox_vram_store_calls(void) { return vram14_stores; }
uint32_t xbox_vram_move_calls(void) { return vram14_moves; }
uint32_t xbox_vram_bad_rects(void) { return vram14_bad; }
uint32_t xbox_vram_last_x(void) { return vram14_x; }
uint32_t xbox_vram_last_y(void) { return vram14_y; }
uint32_t xbox_vram_last_w(void) { return vram14_w; }
uint32_t xbox_vram_last_h(void) { return vram14_h; }
uint32_t xbox_vram_last_colour(void) { return vram14_rgb555; }
uint32_t xbox_vram_last_pixels(void) { return vram14_last_pixels; }
/* Whole-span validation before a replay-only blend. The caller has
 * already clipped to the draw area and established exclusive access. */
uint16_t *blend_span_live(unsigned x,unsigned y,unsigned w,unsigned h){
    if(!w || !h || x>=512 || y>=512 || w>512-x || h>512-y ||
       shot_live.n || x_live.pending)return NULL;
    return vram14_pixels+y*1024+x;
}
static uint16_t original_live[225][256];
/* The right half never requires a deferred framebuffer flush. */
const uint16_t *texture_row_live(unsigned x,unsigned y,unsigned words){
    if(shot_live.replaying || x<512 || x>=1024 || y>=512 || words>1024-x)return NULL;
    return vram14_pixels+y*1024+x;
}
uint16_t xbox_vram_pixel(uint32_t x, uint32_t y) {
    if (x >= XBOX_vram_VRAM_WIDTH || y >= XBOX_vram_VRAM_HEIGHT) return 0;
    if(shot_live.replaying && x>=512 && x<768 && y<225)return original_live[y][x-512];
    if(x<512 && intersects_live(x,y,1,1))flush_page_live();
    if(x<512 && x_live.pending){++x_live.reads;x_live_drain();}
    return vram14_pixels[y * XBOX_vram_VRAM_WIDTH + x];
}

static void vram14_trap(void) {
    ++vram14_bad;
#ifdef XBOX_vram_HOST_TEST
    xbox_vram_test_trap();
#else
    wasm_rt_trap(WASM_RT_TRAP_OOB);
#endif
}
static int16_t vram14_s16(const uint8_t *p) {
    return (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
/* The PS1 RECT is four little-endian signed 16-bit fields: x,y,w,h.
   Keep a copy of the rectangle before asking for any bulk guest buffer. */
typedef struct {
    uint32_t x,y,w,h,count;
} Vram14Rect;
static Vram14Rect vram14_rect(uint32_t ptr) {
    const uint8_t *p = xbox_memory_guest_checked(ptr, 8u);
    int32_t x = vram14_s16(p), y = vram14_s16(p + 2);
    int32_t w = vram14_s16(p + 4), h = vram14_s16(p + 6);
    Vram14Rect r;
    if (x < 0 || y < 0 || w < 0 || h < 0 ||
        x > (int32_t)XBOX_vram_VRAM_WIDTH || y > (int32_t)XBOX_vram_VRAM_HEIGHT ||
        w > (int32_t)XBOX_vram_VRAM_WIDTH - x ||
        h > (int32_t)XBOX_vram_VRAM_HEIGHT - y) {
        vram14_trap();
        r.x=r.y=r.w=r.h=r.count=0;
        return r;
    }
    r.x=(uint32_t)x; r.y=(uint32_t)y;
    r.w=(uint32_t)w; r.h=(uint32_t)h; r.count=r.w*r.h;
    vram14_x=r.x; vram14_y=r.y; vram14_w=r.w; vram14_h=r.h;
    vram14_last_pixels=r.count;
    return r;
}
/* R in low 5 bits, G in bits 5..9, B in 10..14.  Clear leaves mask bit 0.
   Values are truncated to uint8_t exactly like open-spyro's PC bridge. */
static uint16_t vram14_rgb(uint32_t r,uint32_t g,uint32_t b) {
    return (uint16_t)((((uint8_t)r >> 3) & 31u) |
                      ((((uint8_t)g >> 3) & 31u) << 5) |
                      ((((uint8_t)b >> 3) & 31u) << 10));
}

unsigned clear_render[2];
void w2c_env_Draw_ClearImage(struct w2c_env *env, uint32_t rect,
                             uint32_t red, uint32_t green, uint32_t blue) {
    Vram14Rect r;
    uint32_t yy;
    (void)env;
    r=vram14_rect(rect);
    if(r.x+r.w>512)stamp_live(++x_live_revision,r.x,r.y,r.w,r.h);
    uint64_t before=xbox_timing_read_tsc();
    x_live_clear(r.x,r.y,r.w,r.h);
    uint64_t fill=xbox_timing_read_tsc();
    clear_render[0]+=(unsigned)(fill-before);
    vram14_rgb555=vram14_rgb(red,green,blue);
    for (yy=0; yy<r.h; ++yy) {
        uint32_t xx;
        uint16_t *dst = &vram14_pixels[(r.y+yy)*XBOX_vram_VRAM_WIDTH+r.x];
        if(!vram14_rgb555)memset(dst,0,r.w*2);
        else{
            uint32_t pair=vram14_rgb555*65537u;
            for(xx=0;xx+1<r.w;xx+=2)__builtin_memcpy(dst+xx,&pair,4);
            if(xx<r.w)dst[xx]=(uint16_t)pair;
        }
    }
    clear_render[1]+=(unsigned)(xbox_timing_read_tsc()-fill);
    ++vram14_clears;
}
static void backup_live(void){
    for(unsigned y=0;y<225;y++)memcpy(original_live[y],vram14_pixels+y*1024+512,512);
}
void w2c_env_Draw_LoadImage(struct w2c_env *env, uint32_t rect,
                            uint32_t guest_src) {
    Vram14Rect r;
    const uint8_t *src;
    uint32_t yy;
    (void)env;
    r=vram14_rect(rect);
    if (!r.count) { ++vram14_loads; return; }
    src=xbox_memory_guest_checked(guest_src, (uint64_t)r.count*2u);
    if(shot_live.n){
        if(r.x>=512 && r.x+r.w<=768 && r.y+r.h<=225){
            if(!shot_live.shadow){
                backup_live();
                shot_live.shadow=1;++shot_live.backups;
            }
        }else if(r.x+r.w>512 || intersects_live(r.x,r.y,r.w,r.h))flush_page_live();
    }
    if(x_live.pending && before_upload_live(r.x,r.y,r.w,r.h))backup_live();
    if(r.x+r.w>512)stamp_live(++x_live_revision,r.x,r.y,r.w,r.h);
    /* memcpy bytes keeps original PS1 16-bit pixels (including mask bits). */
    for (yy=0;yy<r.h;++yy)
        memcpy(&vram14_pixels[(r.y+yy)*XBOX_vram_VRAM_WIDTH+r.x],
               src+(size_t)yy*r.w*2u, (size_t)r.w*2u);
    if(r.x==512 && r.y==256 && r.w==512 && r.h==256)patch_storage_live(vram14_pixels,src);
    if(x_live_logo_rect(r.x,r.y,r.w,r.h))++x_live_uploads;
    ++vram14_loads;
}
void w2c_env_Draw_StoreImage(struct w2c_env *env, uint32_t rect,
                             uint32_t guest_dst) {
    Vram14Rect r;
    uint8_t *dst;
    uint32_t yy;
    (void)env;
    r=vram14_rect(rect);
    if (!r.count) { ++vram14_stores; return; }
    extern int pendingWrites_pause(unsigned,unsigned,unsigned,unsigned);
    if(x_live.pending && (r.x<512 || pendingWrites_pause(r.x,r.y,r.w,r.h))){
        ++x_live.transfers;x_live_drain();
    }
    dst=xbox_memory_guest_checked(guest_dst, (uint64_t)r.count*2u);
    if(intersects_live(r.x,r.y,r.w,r.h))flush_page_live();
    for (yy=0;yy<r.h;++yy)
        memcpy(dst+(size_t)yy*r.w*2u,
               &vram14_pixels[(r.y+yy)*XBOX_vram_VRAM_WIDTH+r.x],
               (size_t)r.w*2u);
    ++vram14_stores;
}
void w2c_env_Draw_MoveImage(struct w2c_env *env, uint32_t rect,
                            uint32_t dst_x, uint32_t dst_y) {
    Vram14Rect r;
    uint32_t yy;
    (void)env;
    r=vram14_rect(rect);
    if (dst_x > XBOX_vram_VRAM_WIDTH || dst_y > XBOX_vram_VRAM_HEIGHT ||
        r.w > XBOX_vram_VRAM_WIDTH - dst_x ||
        r.h > XBOX_vram_VRAM_HEIGHT - dst_y) {
        vram14_trap();
        return;
    }
    if(x_live.pending){++x_live.transfers;x_live_drain();}
    flush_page_live();
    if(dst_x+r.w>512)stamp_live(++x_live_revision,dst_x,dst_y,r.w,r.h);
    if (dst_y > r.y && dst_y < r.y+r.h) {
        for (yy=r.h;yy>0;--yy) {
            const uint32_t line=yy-1;
            memmove(&vram14_pixels[(dst_y+line)*XBOX_vram_VRAM_WIDTH+dst_x],
                    &vram14_pixels[(r.y+line)*XBOX_vram_VRAM_WIDTH+r.x],
                    (size_t)r.w*2u);
        }
    } else {
        for (yy=0;yy<r.h;++yy)
            memmove(&vram14_pixels[(dst_y+yy)*XBOX_vram_VRAM_WIDTH+dst_x],
                    &vram14_pixels[(r.y+yy)*XBOX_vram_VRAM_WIDTH+r.x],
                    (size_t)r.w*2u);
    }
    ++vram14_moves;
}
