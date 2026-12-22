#include "platform_dirty.h"
#ifdef X_live_DIRTY_TILES
Dirty_live dirty_live;
#endif
#include "../native_packet_size.h"
#include "platform_line.h"
#include "platform_f3.h"
uint32_t x_live_lines,x_live_f3[4];
#include "platform_defer.h"
#include "platform_ft3.h"
#include "../worker_profile.h"
/* Xbox_gpu: exact edge stepping optimisation on Xbox_queue renderer. */
/* Xbox_queue: bounded PS1 GP0 20/30/38/3C/34/2A into shared Xbox_vram VRAM.
 * Opaque GP0 20 F3 (4), 30 G3 (6), 38 G4 (8), 3C GT4 (12), 34 GT3 (9).
 * GP0 2A: semi-transparent monochrome quad (5), bounded 4-mode RGB555 blend.
 * G4 is split into triangles (v0,v1,v2) and (v1,v2,v3) through
 * the proven Gouraud renderer. This is NOT pixel-exact PS1 rasterization.
 * Unsupported opcodes/state still trap; no extra VRAM/PS1 RAM.
 * Textured GT4 uses VRAM texture/CLUT sampling, approximate modulation and
 * diagonal-split triangle interpolation, NOT pixel-exact PS1 hardware.
 */
#include "write_gpu.h"
#include "../backend_skip.h"
#include "render_gpu.h"
#include "surface_gpu.h"
#include "texture_gpu.h"
#include "draw_gpu.h"
#include "submit_gpu.h"
#include "queue_gpu.h"
#include "vram_vram.h"
#include <limits.h>
#include "triangle_triangle.h"
#include "state_gpu_state.h"
#include <stdint.h>
#include <stddef.h>
extern int xbox_memory_guest_valid(uint64_t addr,uint64_t bytes);
extern uint8_t *xbox_memory_guest_checked(uint64_t addr,uint64_t bytes);
extern int xbox_bridge_capture_guest_packet(uint32_t addr,uint32_t max_words);
extern uint32_t xbox_mask_mask_set(void);
extern uint32_t xbox_mask_mask_check(void);
uint64_t x_live_revision;
static Xbox_write_GpuStats x_write_gpu;
/* Xbox_queue: per-FLUSH packet budget plus an independent lifetime ceiling.
 * Flush is the existing Draw_FlushBuffer import; the PS1 VRAM is NEVER
 * cleared by a checkpoint. Unflushed guests cannot bypass the batch cap.
 * Keep cumulative render counters for the diagnostic pages. */
static uint32_t x_queue_batch_start, x_queue_last_batch, x_queue_peak_batch, x_queue_flushes;
uint32_t xbox_queue_batch_pending(void){return x_write_gpu.accepted-x_queue_batch_start;}
uint32_t xbox_queue_batch_last(void){return x_queue_last_batch;}
uint32_t xbox_queue_batch_peak(void){return x_queue_peak_batch;}
uint32_t xbox_queue_flush_count(void){return x_queue_flushes;}
void xbox_queue_gpu_flush_checkpoint(void){
    uint32_t n=xbox_queue_batch_pending();
    x_queue_last_batch=n;
    if(n>x_queue_peak_batch)x_queue_peak_batch=n;
    x_queue_batch_start=x_write_gpu.accepted;
    ++x_queue_flushes;
}

static uint32_t x_render_g3_count, x_render_f3_count, x_render_f3_pixels;
static uint32_t x_render_flat_rgb, x_render_flat_xy[3], x_render_last_consumed;
static uint32_t x_surface_quad_count, x_surface_quad_pixels, x_surface_quad_degenerate;
static uint32_t x_surface_quad_rgb[4], x_surface_quad_xy[4];
#include "platform_ft4.h"
#include "platform_f4.h"
static uint32_t f4_accepted;
uint32_t x_live_f4_count(void){return f4_accepted;}
static uint32_t ft4_accepted;
uint32_t x_live_gt4_semi,x_live_ft4_semi,x_live_semi[4],x_live_ft3,x_live_g3[4],x_live_g4[4];
uint32_t xbox_quad_ft4_count(void){return ft4_accepted;}
static uint32_t x_texture_gt4_count, x_texture_gt4_pixels, x_texture_transparent;
/* Keep the last UV words packed. The diagnostic screen can extract
 * page, palette and depth once instead of updating duplicate fields
 * on every textured triangle and quad in live gameplay. */
static uint32_t x_texture_last_uv[4];
static uint32_t x_draw_gt3_count, x_draw_gt3_pixels, x_draw_gt3_transparent;
static uint32_t x_draw_last_uv[3];
/* 1024x512-bit stamped coverage per quad avoids double semi-blending the
 * shared diagonal. 64 KiB in host RAM; never guest PS1 RAM/VRAM. */
static uint8_t x_submit_coverage[1024u*512u/8u];
static uint32_t x_submit_mode_seen,x_submit_abr,x_submit_mode_origin;
static uint32_t x_submit_count,x_submit_pixels,x_submit_duplicate_pixels,x_submit_clipped,x_submit_degenerate;
static uint32_t x_submit_last_color,x_submit_last_v[4],x_submit_last_bg,x_submit_last_fg,x_submit_last_out;
uint32_t xbox_submit_quad_count(void){return x_submit_count;}
uint32_t xbox_submit_quad_pixels(void){return x_submit_pixels;}
uint32_t xbox_submit_quad_duplicates(void){return x_submit_duplicate_pixels;}
uint32_t xbox_submit_quad_clipped(void){return x_submit_clipped;}
uint32_t xbox_submit_quad_degenerate(void){return x_submit_degenerate;}
uint32_t xbox_submit_last_colour(void){return x_submit_last_color;}
uint32_t xbox_submit_last_xy(uint32_t i){return i<4u?x_submit_last_v[i]:0u;}
uint32_t xbox_submit_blend_known(void){return x_submit_mode_seen;}
uint32_t xbox_submit_blend_mode(void){return x_submit_abr;}
uint32_t xbox_submit_blend_source(void){return x_submit_mode_origin;}
uint32_t xbox_submit_last_bg(void){return x_submit_last_bg;}
uint32_t xbox_submit_last_fg(void){return x_submit_last_fg;}
uint32_t xbox_submit_last_out(void){return x_submit_last_out;}
/* Only GP0(E1h) is a draw-mode command. Other GP0 environment words
 * (like E4h area-end) must NOT be treated as a texture page. */
void xbox_submit_draw_mode_word(uint32_t word){
    if((word>>24)==0xE1u){
        x_submit_abr=(word>>5)&3u;x_submit_mode_seen=1u;x_submit_mode_origin=2u;
    }
}
static void x_submit_latch_texture_page(uint32_t word){
    /* Textured polygon page attribute updates GPU draw-mode ABR bits. */
    x_submit_abr=(word>>5)&3u;x_submit_mode_seen=1u;x_submit_mode_origin=1u;
}
/* PS1 approximate 5-bit channel equations, saturating into [0,31]. */
static uint32_t x_submit_blend5(uint32_t back,uint32_t fore,uint32_t abr){
    switch(abr){
      case 0u: return (back>>1)+(fore>>1);
      case 1u: return back+fore>31u?31u:back+fore;
      case 2u: return back>fore?back-fore:0u;
      default: return back+(fore>>2)>31u?31u:back+(fore>>2);
    }
}
uint16_t xbox_submit_blend_rgb555(uint16_t back,uint16_t fore,uint32_t abr){
    uint32_t r,g,b;
    if(abr>3u)return back;
    r=x_submit_blend5(back&31u,fore&31u,abr);
    g=x_submit_blend5((back>>5)&31u,(fore>>5)&31u,abr);
    b=x_submit_blend5((back>>10)&31u,(fore>>10)&31u,abr);
    /* Untextured polygon writes clear bit15 unless mask-write enabled,
     * which the existing GPU validator explicitly rejects. */
    return (uint16_t)(r|(g<<5)|(b<<10));
}
uint32_t xbox_draw_gt3_count(void){return x_draw_gt3_count;}
uint32_t xbox_draw_gt3_pixels(void){return x_draw_gt3_pixels;}
uint32_t xbox_draw_gt3_transparent(void){return x_draw_gt3_transparent;}
uint32_t xbox_draw_gt3_tpage(void){return x_draw_last_uv[1]>>16;}
uint32_t xbox_draw_gt3_clut(void){return x_draw_last_uv[0]>>16;}
uint32_t xbox_draw_gt3_depth(void){return x_draw_last_uv[1]>>23&3u;}
uint32_t xbox_draw_gt3_uv(uint32_t i){return i<3u?(x_draw_last_uv[i]&0xffffu):0u;}
uint32_t xbox_texture_gt4_count(void){return x_texture_gt4_count;}
uint32_t xbox_texture_gt4_pixels(void){return x_texture_gt4_pixels;}
uint32_t xbox_texture_gt4_transparent(void){return x_texture_transparent;}
uint32_t xbox_texture_gt4_tpage(void){return x_texture_last_uv[1]>>16;}
uint32_t xbox_texture_gt4_clut(void){return x_texture_last_uv[0]>>16;}
uint32_t xbox_texture_gt4_depth(void){return x_texture_last_uv[1]>>23&3u;}
uint32_t xbox_texture_gt4_uv(uint32_t i){return i<4u?(x_texture_last_uv[i]&0xffffu):0u;}
uint32_t xbox_surface_quad_count(void){return x_surface_quad_count;}
uint32_t xbox_surface_quad_pixels(void){return x_surface_quad_pixels;}
uint32_t xbox_surface_quad_degenerate(void){return x_surface_quad_degenerate;}
uint32_t xbox_surface_quad_rgb(uint32_t i){return i<4u?x_surface_quad_rgb[i]:0u;}
uint32_t xbox_surface_quad_xy(uint32_t i){return i<4u?x_surface_quad_xy[i]:0u;}
uint32_t xbox_render_g3_count(void){return x_render_g3_count;}
uint32_t xbox_render_f3_count(void){return x_render_f3_count;}
uint32_t xbox_render_f3_pixels(void){return x_render_f3_pixels;}
uint32_t xbox_render_flat_rgb(void){return x_render_flat_rgb;}
uint32_t xbox_render_flat_xy(uint32_t i){return i<3u?x_render_flat_xy[i]:0u;}
uint32_t xbox_render_last_consumed(void){return x_render_last_consumed;}
/* Add at most the original 4096 packets per measured flight frame.
 * The 8192 per-flush cap and packet validation remain independent. */
#include "platform_capture.h"
#include "platform_burst.h"
static uint32_t x_sample_ceiling=XBOX_queue_LIFETIME_MAX;
uint32_t x_sample_packet_limit(void){return x_sample_ceiling;}
void x_sample_select_budget(uint32_t flight){
    x_sample_ceiling=flight==2?X_live_TITLE_PACKETS:XBOX_queue_LIFETIME_MAX+(flight?X_sample_CAP*4096u:0u);
}
void xbox_write_gpu_reset(void){
    x_live_finish();
    x_sample_select_budget(0);
    Xbox_write_GpuStats z={0};x_write_gpu=z;
    x_queue_batch_start=x_queue_last_batch=x_queue_peak_batch=x_queue_flushes=0u;
    x_render_g3_count=x_render_f3_count=x_render_f3_pixels=0u;
    x_render_flat_rgb=x_render_last_consumed=0u;
    x_render_flat_xy[0]=x_render_flat_xy[1]=x_render_flat_xy[2]=0u;
    x_surface_quad_count=x_surface_quad_pixels=x_surface_quad_degenerate=0u;
    for(uint32_t k=0;k<4u;++k){x_surface_quad_xy[k]=x_surface_quad_rgb[k]=0u;x_texture_last_uv[k]=0u;}
    x_live_gt4_semi=x_live_ft4_semi=x_live_lines=x_live_ft3=f4_accepted=ft4_accepted=0;
    for(unsigned j=0;j<4;j++)x_live_f3[j]=x_live_g4[j]=x_live_g3[j]=x_live_semi[j]=0;
    x_texture_gt4_count=x_texture_gt4_pixels=x_texture_transparent=0u;
    x_draw_gt3_count=x_draw_gt3_pixels=x_draw_gt3_transparent=0u;
    for(uint32_t k=0u;k<3u;++k)x_draw_last_uv[k]=0u;
    x_submit_mode_seen=x_submit_abr=x_submit_mode_origin=0u;
    x_submit_count=x_submit_pixels=x_submit_duplicate_pixels=x_submit_clipped=x_submit_degenerate=0u;
    x_submit_last_color=x_submit_last_bg=x_submit_last_fg=x_submit_last_out=0u;
    for(uint32_t k=0u;k<4u;++k)x_submit_last_v[k]=0u;
    /* No need to clear coverage until an actual semi-transparent quad. */
}
Xbox_write_GpuStats xbox_write_gpu_snapshot(void){return x_write_gpu;}
uint32_t xbox_write_gpu_accepted(void){return x_write_gpu.accepted;}
static uint32_t x_write_u32le(const uint8_t *p){
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static uint32_t x_write_fail(uint32_t status){
    ++x_write_gpu.failures;x_write_gpu.last_error=status;return 0u;
}
static void x_write_pixel(void *ctx,int32_t x,int32_t y,uint32_t rgb){
    uint16_t c;
    (void)ctx;
    c=xbox_write_vram_plot_rgb(x,y,rgb);
    if(!x_write_gpu.wrote_pixels){x_write_gpu.first_x=(uint32_t)x;x_write_gpu.first_y=(uint32_t)y;}
    x_write_gpu.last_x=(uint32_t)x;x_write_gpu.last_y=(uint32_t)y;
    x_write_gpu.last_rgb555=c;x_write_gpu.wrote_pixels=1u;
}
/* All four vertices must be representable for BOTH triangles before any
 * pixel mutation.  Preflight once so a bad fourth vertex cannot leave a
 * half-rendered quad in PS1 VRAM.  The per-triangle renderer also validates
 * draw-area/offset and may reject unsupported conditions. */
static int x_surface_quad_preflight(const uint32_t *words,const Xbox_state_GpuState *s){
    uint32_t k;
    int32_t dx=(int32_t)s->offset_x,dy=(int32_t)s->offset_y;
    if(dx < -1024 || dx > 1023 || dy < -512 || dy > 511)return 0;
    for(k=0;k<4u;++k){
        uint32_t xy=words[k*2u+1u];
        int32_t x=(int16_t)(uint16_t)xy;
        int32_t y=(int16_t)(uint16_t)(xy>>16);
        if((int64_t)x+dx<INT16_MIN || (int64_t)x+dx>INT16_MAX ||
           (int64_t)y+dy<INT16_MIN || (int64_t)y+dy>INT16_MAX)return 0;
    }
    return 1;
}
/* Texture page from GP0 3Ch vertex-1 UV high halfword; palette from
 * vertex-0 UV high halfword.  The caller already verified masks/area.
 * Nonzero GPU texture windows and unrecognised texture-page bits are
 * deliberately unsupported until the exact state encoding is implemented. */
typedef struct X_texture_V {
    int32_t x,y;
    uint32_t r,g,b,u,v;
} X_texture_V;
#include "../native_flame.h"
typedef struct X_texture_Tex {
    uint32_t page_x,page_y,depth,clut_x,clut_y,semi,abr,flame;
} X_texture_Tex;
typedef struct X_texture_Stats { uint32_t pixels,transparent,degenerate,clipped; } X_texture_Stats;
static int64_t x_texture_edge(const X_texture_V*a,const X_texture_V*b,int32_t x,int32_t y){
    int64_t px=(int64_t)x*2+1,py=(int64_t)y*2+1;
    return (px-(int64_t)a->x*2)*((int64_t)b->y-a->y)*2
          -(py-(int64_t)a->y*2)*((int64_t)b->x-a->x)*2;
}
static int64_t x_texture_area(const X_texture_V*a,const X_texture_V*b,const X_texture_V*c){
    return ((int64_t)b->x-a->x)*((int64_t)c->y-a->y)
          -((int64_t)b->y-a->y)*((int64_t)c->x-a->x);
}
static uint32_t x_texture_interp(int64_t a,uint32_t aa,int64_t b,uint32_t bb,
                           int64_t c,uint32_t cc,int64_t total){
    int64_t q=(a*aa+b*bb+c*cc+total/2)/total;
    return (uint32_t)(q<0?0:q>255?255:q);
}
static uint32_t x_texture_modulate(uint16_t tex,uint32_t r,uint32_t g,uint32_t b){
    uint32_t rr=((tex&31u)*r+64u)>>7;
    uint32_t gg=(((tex>>5)&31u)*g+64u)>>7;
    uint32_t bb=(((tex>>10)&31u)*b+64u)>>7;
    if(rr>31)rr=31;
    if(gg>31)gg=31;
    if(bb>31)bb=31;
    return (tex&0x8000u)|rr|(gg<<5)|(bb<<10);
}
static uint16_t x_texture_sample(const X_texture_Tex*t,uint32_t u,uint32_t v){
    if(t->flame)return flame_pixel_live(u,v);
    uint32_t x=t->page_x,y=t->page_y+v;
    uint16_t w;
    if(t->depth==0u){
        x=(x+(u>>2))&1023u;
        w=xbox_vram_pixel(x,y);
        w=(uint16_t)((w>>((u&3u)*4u))&15u);
        return xbox_vram_pixel(t->clut_x+w,t->clut_y);
    }
    if(t->depth==1u){
        x=(x+(u>>1))&1023u;
        w=xbox_vram_pixel(x,y);
        w=(uint16_t)((w>>((u&1u)*8u))&255u);
        return xbox_vram_pixel(t->clut_x+w,t->clut_y);
    }
    return xbox_vram_pixel((x+u)&1023u,y);
}
/* Both paths prove offset bounds before checking individual corners. */
/* OT storage may be byte-aligned. Read only proven complete words. */
static inline uint32_t readWireWord(const void *w,unsigned i){
    uint32_t v;
    __builtin_memcpy(&v,(const uint8_t *)w+4*i,4);
    return v;
}
static inline int fits_resident(const void *w,int32_t ox,int32_t oy,unsigned vertices){
    unsigned i;
    if(!ox && !oy)return 1; /* signed 16-bit wire coordinates already fit */
    /* Equal high two bits on both signed halfwords means [-16384,16383].
     * The checked offset cannot overflow either coordinate in that range.
     * Extreme vertices still take the exact signed checks below. */
    uint32_t a=readWireWord(w,1),b=readWireWord(w,4),c=readWireWord(w,7),d=vertices==4?readWireWord(w,10):0;
    uint32_t signs=(a^(a>>1))|(b^(b>>1))|(c^(c>>1))|(d^(d>>1));
    if(!(signs&0x40004000u))return 1;
    for(i=0;i<vertices;++i){
        uint32_t xy=readWireWord(w,i*3+1);
        int32_t xx=(int16_t)xy+ox,yy=(int16_t)(xy>>16)+oy;
        if(xx<INT16_MIN || xx>INT16_MAX || yy<INT16_MIN || yy>INT16_MAX)return 0;
    }
    return 1;
}
/* All draw paths validate the canonical wire. Most packets are retired by a
 * covering clear, so leave CPU-only colours and UVs packed until raster time. */
static inline int validate_tex_live(const uint32_t*w,const Xbox_state_GpuState *st,
                                  X_texture_Tex *t,uint32_t vertices){
    uint32_t clut=(w[2]>>16)&0xffffu,tpage=(w[5]>>16)&0xffffu;
    uint32_t depth=(tpage>>7)&3u;
    int32_t ox=(int32_t)st->offset_x,oy=(int32_t)st->offset_y;
    if(ox < -1024 || ox > 1023 || oy < -512 || oy > 511)return 0;
    if(st->win_x || st->win_y || st->win_w || st->win_h)return 0;
    if(depth==3u || (tpage&~0x07ffu))return 0;
    t->semi=(w[0]>>24)==0x36u || (w[0]>>24)==0x3eu;t->abr=(tpage>>5)&3u;
    t->depth=depth;t->page_x=(tpage&15u)*64u;
    t->clut_x=(clut&63u)*16u;
    if(depth<2u && t->clut_x+(depth==0u?16u:256u)>1024u)return 0;
    return fits_resident(w,ox,oy,vertices);
}
/* The checked enqueue only needs X bounds, depth and blend state.
 * Resolve Y and the private ribbon only on CPU sampling or upload checks. */
static inline void sample_state_live(const uint32_t *w,X_texture_Tex *t){
    unsigned clut=w[2]>>16,tpage=w[5]>>16;
    t->flame=flame_key_live(tpage,clut);
    t->page_y=((tpage>>4)&1u)*256u;
    t->clut_y=(clut>>6)&0x1ffu;
}
static void unpack_tex_live(const uint32_t*w,const Xbox_state_GpuState *st,X_texture_V v[4],uint32_t vertices){
    for(unsigned i=0;i<vertices;++i){
        uint32_t col=w[i*3u],xy=w[i*3u+1u],uv=w[i*3u+2u];
        v[i].x=(int16_t)xy+(int32_t)st->offset_x;
        v[i].y=(int16_t)(xy>>16)+(int32_t)st->offset_y;
        v[i].r=col&255u;v[i].g=(col>>8)&255u;v[i].b=(col>>16)&255u;
        v[i].u=uv&255u;v[i].v=(uv>>8)&255u;
    }
}
#include "../scan_raster.inc"
#include "../raster_raster.inc"
#include "platform_raster.inc"
static X_texture_Stats x_texture_draw_triangle(uint32_t quad,const X_texture_V *v,const X_texture_Tex*t,
                                   const Xbox_state_GpuState*st){
    X_texture_Stats out={0,0,0,0};
    int32_t minx,maxx,miny,maxy,x,y;int32_t i;
    int64_t area=x_texture_area(&v[0],&v[1],&v[2]);
    int64_t sign=area<0?1:-1,total=(area<0?-area:area)*4;
    if(!area){out.degenerate=1;return out;}
    minx=maxx=v[0].x;miny=maxy=v[0].y;
    for(i=1;i<3;i++){
        if(v[i].x<minx)minx=v[i].x;
        if(v[i].x>maxx)maxx=v[i].x;
        if(v[i].y<miny)miny=v[i].y;
        if(v[i].y>maxy)maxy=v[i].y;
    }
    const int small=(maxx-minx<=2048 && maxy-miny<=2048 && total<=16777216);
    if(minx<(int32_t)st->area_x0){minx=(int32_t)st->area_x0;out.clipped=1;}
    if(miny<(int32_t)st->area_y0){miny=(int32_t)st->area_y0;out.clipped=1;}
    if(maxx>(int32_t)st->area_x1){maxx=(int32_t)st->area_x1;out.clipped=1;}
    if(maxy>(int32_t)st->area_y1){maxy=(int32_t)st->area_y1;out.clipped=1;}
    if(!t->semi && !t->flame && x_scan_fast && minx<=maxx && miny<=maxy) {
        if(small && t->depth==1 && total<=65536 && x_textured_fast)
            return x_textured_draw(v,t,minx,maxx,miny,maxy,(int32_t)sign,(uint32_t)total,out);
        if(small && !t->depth && total<=65536 && x_raster_fast)
            return x_raster_draw(v,t,minx,maxx,miny,maxy,(int32_t)sign,(uint32_t)total,out);
        if(small)
            return x_scan_draw(v,t,minx,maxx,miny,maxy,(int32_t)sign,(uint32_t)total,out);
        ++x_scan_wide_triangles;
    }
    /* Xbox_gpu: identical signed 64-bit edge values, advanced per pixel.
       x_texture_edge has an additional *2 factor versus x_triangle_edge, so its
       horizontal/vertical increments are 4 times the vertex delta.
       Texture samples, interpolation, clipping and VRAM writes stay the same. */
    {
        int64_t row0=x_texture_edge(&v[1],&v[2],minx,miny)*sign;
        int64_t row1=x_texture_edge(&v[2],&v[0],minx,miny)*sign;
        int64_t row2=x_texture_edge(&v[0],&v[1],minx,miny)*sign;
        const int64_t dx0=(int64_t)4*(v[2].y-v[1].y)*sign;
        const int64_t dx1=(int64_t)4*(v[0].y-v[2].y)*sign;
        const int64_t dx2=(int64_t)4*(v[1].y-v[0].y)*sign;
        const int64_t dy0=-(int64_t)4*(v[2].x-v[1].x)*sign;
        const int64_t dy1=-(int64_t)4*(v[0].x-v[2].x)*sign;
        const int64_t dy2=-(int64_t)4*(v[1].x-v[0].x)*sign;
        for(y=miny;y<=maxy;y++){
            int64_t w0=row0,w1=row1,w2=row2;
            for(x=minx;x<=maxx;x++){
                if(w0>=0 && w1>=0 && w2>=0 && (quad!=2 || w2)){ /* second half excludes shared diagonal */
                    uint32_t u,texv,r,g,b,c;
                    uint16_t tex;
                    u=x_texture_interp(w0,v[0].u,w1,v[1].u,w2,v[2].u,total);
                    texv=x_texture_interp(w0,v[0].v,w1,v[1].v,w2,v[2].v,total);
                    tex=x_texture_sample(t,u,texv);
                    if(!tex){++out.transparent;}
                    else{
                        r=x_texture_interp(w0,v[0].r,w1,v[1].r,w2,v[2].r,total);
                        g=x_texture_interp(w0,v[0].g,w1,v[1].g,w2,v[2].g,total);
                        b=x_texture_interp(w0,v[0].b,w1,v[1].b,w2,v[2].b,total);
                        c=x_texture_modulate(tex,r,g,b);
                        if(t->semi && (tex&0x8000u))
                            c=0x8000u|xbox_submit_blend_rgb555(xbox_vram_pixel(x,y),(uint16_t)c,t->abr);
                        xbox_texture_vram_write555(x,y,(uint16_t)c);
                        if(!x_write_gpu.wrote_pixels){x_write_gpu.first_x=(uint32_t)x;x_write_gpu.first_y=(uint32_t)y;}
                        x_write_gpu.last_x=(uint32_t)x;x_write_gpu.last_y=(uint32_t)y;
                        x_write_gpu.last_rgb555=c;x_write_gpu.wrote_pixels=1u;
                        ++out.pixels;
                    }
                }
                w0+=dx0;w1+=dx1;w2+=dx2;
            }
            row0+=dy0;row1+=dy1;row2+=dy2;
        }
    }
    return out;
}
static void x_live_draw_line(const uint32_t *w,const Xbox_state_GpuState *s){
    X_live_Line l;
    int shaded=(w[0]>>24)==0x50;
    if(!x_live_line(&l,w[1],w[shaded?3:2],(int32_t)s->offset_x,(int32_t)s->offset_y))
        __builtin_trap(); /* already checked before capture */
    unsigned n=l.dx>=-l.dy?l.dx:-l.dy,i=0,clipped=0;
    do{
        if((unsigned)l.x>=s->area_x0 && (unsigned)l.x<=s->area_x1 &&
           (unsigned)l.y>=s->area_y0 && (unsigned)l.y<=s->area_y1){
            uint32_t c=shaded?x_live_color(w[0],w[2],i,n):w[0];
            x_write_pixel(0,l.x,l.y,((c&255)<<16)|(c&0xff00)|((c>>16)&255));
            ++x_write_gpu.pixels;
        }else clipped=1;
        ++i;
    }while(x_live_step(&l));
    x_write_gpu.clipped+=clipped;
}
#include "platform_defer.inc"
static uint32_t x_texture_draw_quad(const uint32_t *words,uint32_t consumed,const Xbox_state_GpuState *state,
                              X_texture_Tex *tex){
    X_texture_Stats ra,rb;
    uint32_t i;
    /* The preflight already decoded and validated the four corners.
     * Both triangles are contiguous in the same array (012 and 123). */
    uint32_t measure=x_worker_enabled;
    uint64_t begin=measure?xbox_timing_read_tsc():0;
    int queued=x_live_enqueue(words,state,tex,12);
    if(queued)ra=rb=(X_texture_Stats){0};
    else{
        X_texture_V v[4];
        sample_state_live(words,tex);
        unpack_tex_live(words,state,v,4);
        ra=x_texture_draw_triangle(1,v,tex,state);
        rb=x_texture_draw_triangle(tex->semi && !ra.degenerate?2:1,v+1,tex,state);
    }
    if(measure){
        x_worker_live.gt4+=xbox_timing_read_tsc()-begin;
        x_worker_samples(tex->depth,ra.pixels+ra.transparent+rb.pixels+rb.transparent);
    }
    if(!queued){
        x_texture_gt4_pixels+=ra.pixels+rb.pixels;
        x_texture_transparent+=ra.transparent+rb.transparent;
        x_write_gpu.pixels+=ra.pixels+rb.pixels;
        x_write_gpu.degenerate+=ra.degenerate+rb.degenerate;
        x_write_gpu.clipped+=ra.clipped+rb.clipped;
    }
    x_submit_latch_texture_page((words[5]>>16)&0xffffu);
    ++x_texture_gt4_count;
    for(i=0u;i<4u;++i)x_texture_last_uv[i]=words[3u*i+2u];
    ++x_write_gpu.accepted;x_write_gpu.consumed_words+=consumed;
    if(consumed==9u){++ft4_accepted;if(tex->semi)++x_live_ft4_semi;}
    else if(tex->semi)++x_live_gt4_semi;
    x_render_last_consumed=consumed;
    return consumed;
}
/* GP0(34h) GT3: 3 x (colour, XY, UV), with CLUT in first UV's upper
 * halfword and texture page in second UV's upper halfword. It shares the
 * exact verified sampler, state validator, and VRAM write path of GT4.
 * Nine input words are read and consumed; no padded fourth vertex access. */
static uint32_t x_draw_draw_tri(const uint32_t *words,uint32_t consumed,const Xbox_state_GpuState *state,
                              X_texture_Tex *tex){
    X_texture_Stats r;
    uint32_t measure=x_worker_enabled;
    uint64_t begin=measure?xbox_timing_read_tsc():0;
    int queued=x_live_enqueue(words,state,tex,9);
    if(queued)r=(X_texture_Stats){0};
    else{
        X_texture_V v[4];
        sample_state_live(words,tex);
        unpack_tex_live(words,state,v,3);
        r=x_texture_draw_triangle(0,v,tex,state);
    }
    if(measure){
        x_worker_live.gt3+=xbox_timing_read_tsc()-begin;
        x_worker_samples(tex->depth,r.pixels+r.transparent);
    }
    if(!queued){
        x_draw_gt3_pixels+=r.pixels;
        x_draw_gt3_transparent+=r.transparent;
        x_write_gpu.pixels+=r.pixels;
        x_write_gpu.degenerate+=r.degenerate;
        x_write_gpu.clipped+=r.clipped;
    }
    x_submit_latch_texture_page((words[5]>>16)&0xffffu);
    if(consumed==7u)++x_live_ft3;
    else if(tex->semi)++x_live_semi[tex->abr];
    ++x_draw_gt3_count;
    for(uint32_t i=0u;i<3u;++i)x_draw_last_uv[i]=words[3u*i+2u];
    ++x_write_gpu.accepted;x_write_gpu.consumed_words+=consumed;
    x_render_last_consumed=consumed;
    return consumed;
}
/* 0x2Ah has 1 colour and 4 XY words. Preflight all four vertices,
 * area and offset before any VRAM mutation. Untextured ABE uses the
 * current drawing-mode ABR (not bits of the 0x2A opcode). */
static int x_submit_quad_preflight(const uint32_t *words,const Xbox_state_GpuState *s){
    uint32_t pairs[8];
    for(uint32_t k=0u;k<4u;++k){pairs[2u*k]=words[0];pairs[2u*k+1u]=words[k+1u];}
    return x_surface_quad_preflight(pairs,s);
}
static void x_submit_blend_pixel(void *unused,int32_t x,int32_t y,uint32_t rgb){
    uint32_t idx,byte,bit;
    uint16_t bg,fg,out;
    (void)unused;
    if(x<0 || y<0 || x>=1024 || y>=512)return;
    idx=(uint32_t)y*1024u+(uint32_t)x;byte=idx>>3;bit=1u<<(idx&7u);
    if(x_submit_coverage[byte]&(uint8_t)bit){++x_submit_duplicate_pixels;return;}
    x_submit_coverage[byte]|=(uint8_t)bit;
    bg=xbox_vram_pixel((uint32_t)x,(uint32_t)y);
    fg=(uint16_t)((((rgb>>16)&255u)>>3) |
       (((((rgb>>8)&255u)>>3)&31u)<<5) |
       (((rgb&255u)>>3)<<10));
    out=xbox_submit_blend_rgb555(bg,fg,x_submit_abr);
    xbox_texture_vram_write555(x,y,out);
    x_submit_last_bg=bg;x_submit_last_fg=fg;x_submit_last_out=out;
    if(!x_write_gpu.wrote_pixels){x_write_gpu.first_x=(uint32_t)x;x_write_gpu.first_y=(uint32_t)y;}
    x_write_gpu.last_x=(uint32_t)x;x_write_gpu.last_y=(uint32_t)y;
    x_write_gpu.last_rgb555=out;x_write_gpu.wrote_pixels=1u;
    ++x_submit_pixels;
}
static int x_backend_preflight_g3(const Xbox_triangle_G3 *,const Xbox_state_GpuState *,Xbox_triangle_Stats *);
#include "platform_rect.inc"
static uint32_t x_submit_draw_quad(const uint32_t *w,const Xbox_state_GpuState *st,int replay){
    Xbox_triangle_G3 a,b;
    Xbox_triangle_Stats ra,rb;
    uint32_t g3a[6],g3b[6],old_pixels;
    uint32_t col=0x30000000u|(w[0]&0xffffffu);
    if(!x_submit_mode_seen || !x_submit_quad_preflight(w,st))
        return x_write_fail(XBOX_write_ERROR_STATE);
    g3a[0]=g3a[2]=g3a[4]=col;
    g3a[1]=w[1];g3a[3]=w[2];g3a[5]=w[3];
    g3b[0]=g3b[2]=g3b[4]=col;
    g3b[1]=w[2];g3b[3]=w[3];g3b[5]=w[4];
    if(!xbox_triangle_decode_g3(g3a,6u,&a) || !xbox_triangle_decode_g3(g3b,6u,&b))
        return x_write_fail(XBOX_write_ERROR_RASTER);
    if(!replay && x_live_enabled==2 && xbox_backend_skip_enabled() &&
       st->area_x1<512){
        if(!x_backend_preflight_g3(&a,st,&ra) || !x_backend_preflight_g3(&b,st,&rb))
            return x_write_fail(XBOX_write_ERROR_RASTER);
        x_live_append(w,st,5);
        /* Save ABR in unused private storage, outside the five wire words. */
        entry_atlas(x_live.pending-1u)->words[5]=x_submit_abr;
        ++x_live.quads[x_submit_abr];
        if(x_submit_abr==2)++x_live.fades;
        goto accepted;
    }
    if(!replay)x_live_drain();
    if(replay && rectangle_live(&a,&b,st))return 5u;
    old_pixels=x_submit_pixels;
    uint32_t measure=x_worker_enabled;
    uint64_t begin=measure?xbox_timing_read_tsc():0;
    __builtin_memset(x_submit_coverage,0,sizeof(x_submit_coverage));
    ra=xbox_triangle_raster_g3(&a,(int32_t)st->area_x0,(int32_t)st->area_y0,
        (int32_t)st->area_x1,(int32_t)st->area_y1,
        (int32_t)st->offset_x,(int32_t)st->offset_y,x_submit_blend_pixel,0);
    rb=xbox_triangle_raster_g3(&b,(int32_t)st->area_x0,(int32_t)st->area_y0,
        (int32_t)st->area_x1,(int32_t)st->area_y1,
        (int32_t)st->offset_x,(int32_t)st->offset_y,x_submit_blend_pixel,0);
    if(measure){
        x_worker_live.blend+=xbox_timing_read_tsc()-begin;
    }
    /* Both triangles use the same validated state and signed-16 vertices.
     * Any unexpected rejection remains an explicit failure. */
    if(ra.unsupported || rb.unsupported ||
       (!ra.accepted && !ra.degenerate) || (!rb.accepted && !rb.degenerate))
        return x_write_fail(XBOX_write_ERROR_RASTER);
    if(replay)return 5u;
    x_write_gpu.pixels+=x_submit_pixels-old_pixels;
accepted:
    ++x_submit_count;x_submit_last_color=w[0]&0xffffffu;
    for(uint32_t k=0u;k<4u;++k)x_submit_last_v[k]=w[k+1u];
    x_submit_clipped+=ra.clipped+rb.clipped;
    x_submit_degenerate+=ra.degenerate+rb.degenerate;
    ++x_write_gpu.accepted;x_write_gpu.consumed_words+=5u;
    x_write_gpu.degenerate+=ra.degenerate+rb.degenerate;
    x_write_gpu.clipped+=ra.clipped+rb.clipped;
    x_render_last_consumed=5u;
    return 5u;
}
/* Xbox_audio non-writing validation of 0x20/0x30/0x38 triangle bounds.
 * Must not replace xbox_triangle_raster_g3 for textured/alpha draw modes.
 */
static int x_backend_preflight_g3(const Xbox_triangle_G3 *tri,const Xbox_state_GpuState *s,
                            Xbox_triangle_Stats *out){
    int32_t minx,maxx,miny,maxy;
    int64_t area;
    int i;
    int32_t x[3],y[3];
    *out=(Xbox_triangle_Stats){0,0,0,0,0};
    if(!tri || tri->opcode!=0x30u ||
       s->area_x0>s->area_x1 || s->area_y0>s->area_y1 ||
       s->area_x1>1023u || s->area_y1>511u ||
       (int32_t)s->offset_x < -1024 || (int32_t)s->offset_x>1023 ||
       (int32_t)s->offset_y < -512 || (int32_t)s->offset_y>511)return 0;
    for(i=0;i<3;i++){
        int32_t xx=(int32_t)tri->v[i].x+(int32_t)s->offset_x;
        int32_t yy=(int32_t)tri->v[i].y+(int32_t)s->offset_y;
        if(xx<INT16_MIN || xx>INT16_MAX || yy<INT16_MIN || yy>INT16_MAX)return 0;
        x[i]=xx;y[i]=yy;
    }
    area=((int64_t)x[1]-x[0])*((int64_t)y[2]-y[0])-
         ((int64_t)y[1]-y[0])*((int64_t)x[2]-x[0]);
    if(!area){out->degenerate=1;return 1;}
    minx=maxx=x[0];miny=maxy=y[0];
    for(i=1;i<3;i++){
        if(x[i]<minx)minx=x[i];if(x[i]>maxx)maxx=x[i];
        if(y[i]<miny)miny=y[i];if(y[i]>maxy)maxy=y[i];
    }
    if(minx<(int32_t)s->area_x0){minx=s->area_x0;out->clipped=1;}
    if(miny<(int32_t)s->area_y0){miny=s->area_y0;out->clipped=1;}
    if(maxx>(int32_t)s->area_x1){maxx=s->area_x1;out->clipped=1;}
    if(maxy>(int32_t)s->area_y1){maxy=s->area_y1;out->clipped=1;}
    out->accepted=1;
    if(minx>maxx || miny>maxy)return 1;
    return ((uint64_t)(maxx-minx+1)*(uint64_t)(maxy-miny+1)
            <=1024u*512u);
}

/* Opaque, non-writing path only. The draw area was checked in push_wire:
 * any clipped work rectangle is a subset of that <=1024 by <=512 area.
 * No need to construct an RGB raster vertex or bound that subset again. */
typedef struct {int x,y;unsigned outside;} Opaque_live;
static inline void opaque_triangle_live(Opaque_live a,Opaque_live b,Opaque_live c,Xbox_triangle_Stats *r){
    /* Twice the largest triangle area inside the signed 16-bit square is
     * 65535 squared, strictly below 2^32. Unsigned low-word subtraction
     * therefore has exactly the same zero test as the wide determinant. */
    uint32_t area=(uint32_t)(b.x-a.x)*(uint32_t)(c.y-a.y)
                 -(uint32_t)(b.y-a.y)*(uint32_t)(c.x-a.x);
    r->degenerate+=area==0;
    r->clipped+=(area!=0)&(a.outside|b.outside|c.outside);
}
static inline int opaque_live(const uint32_t *words,unsigned op,const Xbox_state_GpuState *s,Xbox_triangle_Stats *r){
    int dx=(int32_t)s->offset_x,dy=(int32_t)s->offset_y;
    if(dx< -1024 || dx>1023 || dy< -512 || dy>511)return 0;
    unsigned stride=op==0x20?1:2,quad=op==0x38;
    Opaque_live v[4];v[3]=(Opaque_live){0};
    unsigned range=0;
    #pragma GCC unroll 4
    for(unsigned i=0;i<3+quad;i++){
        uint32_t xy=words[1+stride*i];
        int x=(int16_t)xy+dx,y=(int16_t)(xy>>16)+dy;
        range|=(unsigned)(x+32768)|(unsigned)(y+32768);
        v[i]=(Opaque_live){x,y,((unsigned)x-s->area_x0>s->area_x1-s->area_x0) |
                            ((unsigned)y-s->area_y0>s->area_y1-s->area_y0)};
    }
    if(range>65535)return 0;
    *r=(Xbox_triangle_Stats){0};
    opaque_triangle_live(v[0],v[1],v[2],r);
    if(quad)opaque_triangle_live(v[1],v[2],v[3],r);
    return 1;
}

/* A single triangle has no shared quad diagonal. Blend each covered
 * pixel once without touching the F4 coverage map or its statistics. */
static void x_live_g3_pixel(void *mode,int32_t x,int32_t y,uint32_t rgb){
    uint16_t fg=((rgb>>19)&31u)|(((rgb>>11)&31u)<<5)|(((rgb>>3)&31u)<<10);
    uint16_t out=xbox_submit_blend_rgb555(xbox_vram_pixel(x,y),fg,*(const uint32_t *)mode);
    xbox_texture_vram_write555(x,y,out);
    if(!x_write_gpu.wrote_pixels){x_write_gpu.first_x=x;x_write_gpu.first_y=y;}
    x_write_gpu.last_x=x;x_write_gpu.last_y=y;x_write_gpu.last_rgb555=out;x_write_gpu.wrote_pixels=1;
}
static int x_live_decode_g3(const uint32_t *w,Xbox_triangle_G3 *tri){
    uint32_t g[6]={0x30000000u|(w[0]&0xffffffu),w[1],w[2],w[3],w[4],w[5]};
    return xbox_triangle_decode_g3(g,6,tri);
}
static Xbox_triangle_Stats x_live_draw_g3(const uint32_t *w,const Xbox_state_GpuState *s){
    Xbox_triangle_G3 tri;
    uint32_t mode=w[6]; /* private seventh word, never read from guest */
    if(mode>3 || !x_live_decode_g3(w,&tri))__builtin_trap();
    return xbox_triangle_raster_g3(&tri,s->area_x0,s->area_y0,s->area_x1,s->area_y1,
        (int32_t)s->offset_x,(int32_t)s->offset_y,x_live_g3_pixel,&mode);
}

#include "platform_g4.inc"
#ifndef X_live_PACKET
#define X_live_PACKET(a,n,p,len) xbox_bridge_capture_guest_packet(a,n)
#endif
static uint32_t push_wire_live(const uint8_t *mapped,uint32_t guest_addr,uint32_t max_words,uint32_t snapshot[12],
                           Xbox_state_GpuState *captured_state,const Xbox_state_GpuState *state){
    uint32_t local[12],*words=local,g3words[6],i,opcode,required;
    const uint8_t *p;
    Xbox_triangle_G3 tri,tri_second;
    Xbox_triangle_Stats raster,raster_second={0,0,0,0,0};
    /* Worker-owned snapshot shared by preflight, deferred drawing and capture. */
    ++x_write_gpu.calls;
    x_write_gpu.last_guest_addr=guest_addr;x_write_gpu.last_max_words=max_words;
    x_write_gpu.last_opcode=0u;x_write_gpu.last_error=XBOX_write_ERROR_NONE;
    if(!max_words)return x_write_fail(XBOX_write_ERROR_EMPTY);
    /* The generated OT walker has checked the complete remaining span. */
#ifdef X_live_WIRE
    if(!mapped)mapped=X_live_WIRE(guest_addr,max_words);
#endif
    p=mapped;
    if(!p){
        if(!xbox_memory_guest_valid((uint64_t)guest_addr,UINT64_C(4)))
            return x_write_fail(XBOX_write_ERROR_RANGE);
        p=xbox_memory_guest_checked((uint64_t)guest_addr,UINT64_C(4));
        if(!p)return x_write_fail(XBOX_write_ERROR_RANGE);
    }
    opcode=p[3];x_write_gpu.last_opcode=opcode;
    required=wire_words_live[opcode];
    if(!required)return x_write_fail(XBOX_write_ERROR_OPCODE);
    if(max_words<required ||
       (!mapped && !xbox_memory_guest_valid((uint64_t)guest_addr,(uint64_t)required*4u)))
        return x_write_fail(XBOX_write_ERROR_RANGE);
    /* Fail closed on either a runaway unflushed draw batch or excessive
     * total execution. Do NOT silently skip polygons or clear the VRAM. */
    if((x_sample_ceiling && x_write_gpu.accepted>=x_sample_ceiling) ||
       xbox_queue_batch_pending()>=XBOX_queue_BATCH_MAX)
        return x_write_fail(XBOX_write_ERROR_BUDGET);
    /* Mask writes/checks need full PS1 semantics. Do not approximate them. */
    if(xbox_mask_mask_set() || xbox_mask_mask_check())
        return x_write_fail(XBOX_write_ERROR_MASK);
    Xbox_state_GpuState local_state;
    if(!state){local_state=xbox_state_gpu_snapshot();state=&local_state;}
    if(!state->start_calls || !state->end_calls ||
       state->bad_area_coords || state->bad_window_dims ||
       state->area_x0>state->area_x1 || state->area_y0>state->area_y1 ||
       state->area_x1>=1024u || state->area_y1>=512u)
        return x_write_fail(XBOX_write_ERROR_STATE);
    if(!mapped)p=xbox_memory_guest_checked((uint64_t)guest_addr,(uint64_t)required*4u);
    if(!p)return x_write_fail(XBOX_write_ERROR_RANGE);
    /* All polygon writes are clipped to the validated draw area. Deferred
     * draws are restricted to x<512, including at replay time. */
    if(shot_live.n && (state->area_x1>=512 || intersects_live(state->area_x0,state->area_y0,
       state->area_x1-state->area_x0+1,state->area_y1-state->area_y0+1)))flush_page_live();
    if(state->area_x1>=512)invalidate_live(++x_live_revision);
    /* Canonical opaque and textured draws consume their checked wire
     * unchanged. Expansions and private blend words stay in local storage. */
    if(snapshot && (opcode==0x30u || opcode==0x38u || opcode==0x34u ||
                   opcode==0x36u || opcode==0x3cu || opcode==0x3eu))
        words=snapshot;
    if(captured_state)*captured_state=*state;
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    switch(required){
    case 6: __builtin_memcpy(words,p,24); break;
    case 8: __builtin_memcpy(words,p,32); break;
    case 9: __builtin_memcpy(words,p,36); break;
    case 12: __builtin_memcpy(words,p,48); break;
    default:
#endif
        for(i=0;i<required;i++)words[i]=x_write_u32le(p+4u*i);
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    }
#endif
    if(snapshot && words!=snapshot)__builtin_memcpy(snapshot,words,required*sizeof(uint32_t));
    if(opcode==0x28u){
        x_live_expand_f4(words);
        opcode=0x38u;
    }
    if(opcode==0x40u || opcode==0x50u){
        X_live_Line l;
#ifdef X_live_LINE_BEGIN
        X_live_LINE_BEGIN();
#endif
        if(!x_live_line(&l,words[1],words[required-1],(int32_t)state->offset_x,(int32_t)state->offset_y))
            return x_write_fail(XBOX_write_ERROR_RASTER);
        if(!X_live_PACKET(guest_addr,required,p,required))return x_write_fail(XBOX_write_ERROR_CAPTURE);
        if(x_live_enabled==2 && xbox_backend_skip_enabled() && state->area_x1<512){
            x_live_append(words,state,required);
            ++x_live.lines_queued;
        }else{
            x_live_drain();
            x_live_draw_line(words,state);
        }
        if(opcode==0x50u)++x_live.lines50;else ++x_live_lines;
        ++x_write_gpu.accepted;
        x_write_gpu.consumed_words+=required;x_render_last_consumed=required;
        return required;
    }
    if(opcode==0x3au){
        if(!x_submit_mode_seen || x_submit_abr>3)return x_write_fail(XBOX_write_ERROR_STATE);
        if(!x_surface_quad_preflight(words,state) ||
           !x_live_decode_g3(words,&tri) || !x_live_decode_g3(words+2,&tri_second) ||
           !x_backend_preflight_g3(&tri,state,&raster) ||
           !x_backend_preflight_g3(&tri_second,state,&raster_second))
            return x_write_fail(XBOX_write_ERROR_RASTER);
        if(!X_live_PACKET(guest_addr,8,p,required))return x_write_fail(XBOX_write_ERROR_CAPTURE);
        words[8]=x_submit_abr; /* private queue word, never read from guest */
        if(x_live_enabled==2 && xbox_backend_skip_enabled() && state->area_x1<512)
            x_live_append(words,state,9);
        else{
            x_live_drain();
            if(!draw_g4151(words,state,0))return x_write_fail(XBOX_write_ERROR_RASTER);
        }
        ++x_live_g4[words[8]];
        ++x_write_gpu.accepted;x_write_gpu.consumed_words+=8;
        x_write_gpu.degenerate+=raster.degenerate+raster_second.degenerate;
        x_write_gpu.clipped+=raster.clipped+raster_second.clipped;
        x_render_last_consumed=8;
        return 8;
    }
    if(opcode==0x32u || opcode==0x22u){
        if(opcode==0x22u)x_live_expand_f3(words);
        if(!x_submit_mode_seen)return x_write_fail(XBOX_write_ERROR_STATE);
        if(!x_live_decode_g3(words,&tri) || !x_backend_preflight_g3(&tri,state,&raster))
            return x_write_fail(XBOX_write_ERROR_RASTER);
        if(!X_live_PACKET(guest_addr,required,p,required))
            return x_write_fail(XBOX_write_ERROR_CAPTURE);
        words[6]=x_submit_abr;
        if(x_live_enabled==2 && xbox_backend_skip_enabled() && state->area_x1<512){
            x_live_append(words,state,7);
        }else{
            x_live_drain();
            raster=x_live_draw_g3(words,state);
            if(raster.unsupported)return x_write_fail(XBOX_write_ERROR_RASTER);
        }
        if(opcode==0x22u)++x_live_f3[words[6]];else ++x_live_g3[words[6]];
        ++x_write_gpu.accepted;x_write_gpu.consumed_words+=required;
        x_write_gpu.pixels+=raster.drawn_pixels;x_write_gpu.degenerate+=raster.degenerate;
        x_write_gpu.clipped+=raster.clipped;x_render_last_consumed=required;
        return required;
    }
    if(opcode==0x2Au){
        /* ABE requires a known drawing blend mode (GP0 E1 or textured TPage).
         * Preflight BEFORE importing packet and writing VRAM. */
        if(!x_submit_mode_seen || !x_submit_quad_preflight(words,state))
            return x_write_fail(XBOX_write_ERROR_STATE);
        if(!X_live_PACKET(guest_addr,required,p,required))
            return x_write_fail(XBOX_write_ERROR_CAPTURE);
        return x_submit_draw_quad(words,state,0);
    }
    if(opcode==0x3Eu || opcode==0x3Cu || opcode==0x2Eu || opcode==0x2Cu){
        if(opcode==0x2Eu || opcode==0x2Cu)x_quad_expand_ft4(words);
        /* Preflight before capture; no guest writes or aliases. */
        X_texture_Tex t;
        if(!validate_tex_live(words,state,&t,4u))return x_write_fail(XBOX_write_ERROR_STATE);
        if(!X_live_PACKET(guest_addr,required,p,required))
            return x_write_fail(XBOX_write_ERROR_CAPTURE);
        return x_texture_draw_quad(words,required,state,&t);
    }
    if(opcode==0x26u || opcode==0x36u || opcode==0x34u){
        if(opcode==0x26u)x_live_expand_ft3(words);
        X_texture_Tex t;
        /* Preflight the canonical triangle after validating the original span. */
        if(!validate_tex_live(words,state,&t,3u))
            return x_write_fail(XBOX_write_ERROR_STATE);
        if(!X_live_PACKET(guest_addr,required,p,required))
            return x_write_fail(XBOX_write_ERROR_CAPTURE);
        return x_draw_draw_tri(words,required,state,&t);
    }
    /* Keep the ordering of preflight and capture on error too. A bad
     * fourth corner rejects a quad before the packet import. */
    const int skip=xbox_backend_skip_enabled();
    int valid=0;
    if(skip && (opcode==0x20u || opcode==0x30u || opcode==0x38u)){
        valid=opaque_live(words,opcode,state,&raster);
        if(!valid && opcode==0x38u)return x_write_fail(XBOX_write_ERROR_RASTER);
    }else{
        if(opcode==0x20u){
            /* PS1 GP0(20h): colour+opcode, X0Y0, X1Y1, X2Y2.
               Reinterpret it as a G3 triangle with identical per-vertex RGB.
               This reuses the existing tested fill/clip/winding implementation. */
            uint32_t color=0x30000000u|(words[0]&0x00FFFFFFu);
            g3words[0]=g3words[2]=g3words[4]=color;
            g3words[1]=words[1];g3words[3]=words[2];g3words[5]=words[3];
        } else {
            for(i=0;i<6u;i++)g3words[i]=words[i];
            if(opcode==0x38u){
                /* GP0(38h) has 4 colour/XY pairs. The shared diagonal is
                 * v1--v2; both triangles preserve the original vertex RGBs. */
                if(!x_surface_quad_preflight(words,state))
                    return x_write_fail(XBOX_write_ERROR_RASTER);
                g3words[0]=0x30000000u|(g3words[0]&0x00FFFFFFu);
            }
        }
        if(!xbox_triangle_decode_g3(g3words,6u,&tri))
            return x_write_fail(XBOX_write_ERROR_OPCODE);
        if(opcode==0x38u){
            uint32_t second[6];
            second[0]=0x30000000u|(words[2]&0x00FFFFFFu);
            second[1]=words[3];
            second[2]=words[4]; second[3]=words[5];
            second[4]=words[6]; second[5]=words[7];
            if(!xbox_triangle_decode_g3(second,6u,&tri_second))
                return x_write_fail(XBOX_write_ERROR_RASTER);
        }
    }
    /* Capture only the exact 4/5/6/8-word packet, never max_words. */
    if(!X_live_PACKET(guest_addr,required,p,required))
        return x_write_fail(XBOX_write_ERROR_CAPTURE);
    if(!skip)x_live_drain();
    if(skip) {
        if(!valid)return x_write_fail(XBOX_write_ERROR_RASTER);
        xbox_backend_skip_record(opcode);
    } else {
        raster=xbox_triangle_raster_g3(&tri,
             (int32_t)state->area_x0,(int32_t)state->area_y0,
             (int32_t)state->area_x1,(int32_t)state->area_y1,
             (int32_t)state->offset_x,(int32_t)state->offset_y,
             x_write_pixel,0);
        if(raster.unsupported || (!raster.accepted && !raster.degenerate))
            return x_write_fail(XBOX_write_ERROR_RASTER);
        if(opcode==0x38u){
            raster_second=xbox_triangle_raster_g3(&tri_second,
                (int32_t)state->area_x0,(int32_t)state->area_y0,
                (int32_t)state->area_x1,(int32_t)state->area_y1,
                (int32_t)state->offset_x,(int32_t)state->offset_y,
                x_write_pixel,0);
            if(raster_second.unsupported ||
               (!raster_second.accepted && !raster_second.degenerate))
                return x_write_fail(XBOX_write_ERROR_RASTER);
            raster.drawn_pixels+=raster_second.drawn_pixels;
            raster.degenerate+=raster_second.degenerate;
            raster.clipped+=raster_second.clipped;
        }
    }
    if(x_write_gpu.last_opcode==0x28u)++f4_accepted;
    ++x_write_gpu.accepted;x_write_gpu.consumed_words+=required;
    x_write_gpu.pixels+=raster.drawn_pixels;
    x_write_gpu.degenerate+=raster.degenerate;
    x_write_gpu.clipped+=raster.clipped;
    x_render_last_consumed=required;
    if(opcode==0x20u){
        ++x_render_f3_count;x_render_f3_pixels+=raster.drawn_pixels;
        x_render_flat_rgb=words[0]&0x00FFFFFFu;
        x_render_flat_xy[0]=words[1];x_render_flat_xy[1]=words[2];
        x_render_flat_xy[2]=words[3];
    } else if(opcode==0x30u) ++x_render_g3_count;
    else {
        ++x_surface_quad_count;
        x_surface_quad_pixels+=raster.drawn_pixels;
        x_surface_quad_degenerate+=raster.degenerate;
        for(i=0u;i<4u;++i){
            x_surface_quad_rgb[i]=words[2u*i]&0x00FFFFFFu;
            x_surface_quad_xy[i]=words[2u*i+1u];
        }
    }
    return required;
}

uint32_t x_live_push_checked(uint32_t addr,uint32_t max_words,uint32_t snapshot[12],Xbox_state_GpuState *state){
    return push_wire_live(NULL,addr,max_words,snapshot,state,NULL);
}
uint32_t x_live_push(uint32_t addr,uint32_t max_words,uint32_t snapshot[12]){
    return x_live_push_checked(addr,max_words,snapshot,NULL);
}
uint32_t xbox_write_push_prim(uint32_t addr,uint32_t max_words){
    return x_live_push(addr,max_words,0);
}
