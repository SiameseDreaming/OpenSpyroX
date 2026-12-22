/* Included in the Xbox_worker CPU backend after the sampler and modulation code.
 * Per-triangle dispatch only. All data is local except the worker counters. */
#include "scan_raster.h"
volatile uint32_t x_scan_fast;
uint32_t x_scan_fast_triangles, x_scan_wide_triangles, x_scan_fast_samples;

typedef struct {uint32_t w0,w1,w2,u,v,r,g,b;} X_scan_Plane;

static X_scan_Plane x_scan_plane(const X_texture_V *v, uint32_t a, uint32_t b, uint32_t c,
                            uint32_t bias) {
    X_scan_Plane p={.w0=a,.w1=b,.w2=c};
    /* Outside coverage the unsigned numerator may wrap. Addition modulo
     * 2^32 preserves its exact low bits when the scan re-enters coverage. */
#define X_scan_ATTR(k) p.k=a*v[0].k+b*v[1].k+c*v[2].k+bias
    X_scan_ATTR(u); X_scan_ATTR(v); X_scan_ATTR(r); X_scan_ATTR(g); X_scan_ATTR(b);
#undef X_scan_ATTR
    return p;
}

static inline void x_scan_step(X_scan_Plane *p, const X_scan_Plane *d) {
    p->w0+=d->w0; p->w1+=d->w1; p->w2+=d->w2;
    p->u+=d->u; p->v+=d->v; p->r+=d->r; p->g+=d->g; p->b+=d->b;
}

/* For spans <=2048, all edge values in the box fit signed 32 bits
 * (absolute value <= 8*2048*2049). Covered weights are nonnegative and
 * sum to total <= 2^24. Each byte attribute with half-up rounding has
 * numerator <= 255*total+total/2 < 2^32. */
static __attribute__((noinline)) X_texture_Stats x_scan_draw(const X_texture_V *v,const X_texture_Tex *t,
    int32_t minx,int32_t maxx,int32_t miny,int32_t maxy,int32_t sign,
    uint32_t total,X_texture_Stats out) {
    const uint32_t inv=UINT32_MAX/total;
    const X_scan_Plane dx=x_scan_plane(v,4*(v[2].y-v[1].y)*sign,
        4*(v[0].y-v[2].y)*sign,4*(v[1].y-v[0].y)*sign,0);
    const X_scan_Plane dy=x_scan_plane(v,-4*(v[2].x-v[1].x)*sign,
        -4*(v[0].x-v[2].x)*sign,-4*(v[1].x-v[0].x)*sign,0);
    X_scan_Plane row=x_scan_plane(v,(uint32_t)(x_texture_edge(&v[1],&v[2],minx,miny)*sign),
        (uint32_t)(x_texture_edge(&v[2],&v[0],minx,miny)*sign),
        (uint32_t)(x_texture_edge(&v[0],&v[1],minx,miny)*sign),total/2u);
    for(int32_t y=miny;y<=maxy;++y){
        X_scan_Plane p=row;
        for(int32_t x=minx;x<=maxx;++x){
            if(!((p.w0|p.w1|p.w2)&0x80000000u)){
                uint32_t u=x_scan_quotient(p.u,total,inv);
                uint32_t texv=x_scan_quotient(p.v,total,inv);
                uint16_t tex=x_texture_sample(t,u,texv);
                if(!tex){++out.transparent;}
                else{
                    uint32_t r=x_scan_quotient(p.r,total,inv);
                    uint32_t g=x_scan_quotient(p.g,total,inv);
                    uint32_t b=x_scan_quotient(p.b,total,inv);
                    uint32_t c=x_texture_modulate(tex,r,g,b);
                    xbox_texture_vram_write555(x,y,(uint16_t)c);
                    if(!x_write_gpu.wrote_pixels){x_write_gpu.first_x=(uint32_t)x;x_write_gpu.first_y=(uint32_t)y;}
                    x_write_gpu.last_x=(uint32_t)x;x_write_gpu.last_y=(uint32_t)y;
                    x_write_gpu.last_rgb555=c;x_write_gpu.wrote_pixels=1u;
                    ++out.pixels;
                }
            }
            x_scan_step(&p,&dx);
        }
        x_scan_step(&row,&dy);
    }
    ++x_scan_fast_triangles;
    x_scan_fast_samples+=out.pixels+out.transparent;
    return out;
}
