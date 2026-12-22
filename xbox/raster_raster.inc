#include "../raster_math.h"
#include "../raster_profile.h"
volatile uint32_t x_raster_fast;
uint32_t x_raster_samples;

static inline void x_raster_scale(X_scan_Plane *p){
    p->u<<=8; p->v<<=8; p->r<<=8; p->g<<=8; p->b<<=8;
}

/* Only for bounded GT4 halves with validated 4-bit page and CLUT.
 * Each scanline intersects a convex triangle in at most one interval. */
static __attribute__((noinline)) X_texture_Stats x_raster_draw(const X_texture_V *v,const X_texture_Tex *t,
    int32_t minx,int32_t maxx,int32_t miny,int32_t maxy,int32_t sign,
    uint32_t total,X_texture_Stats out) {
    X_scan_Plane dx=x_scan_plane(v,4*(v[2].y-v[1].y)*sign,
        4*(v[0].y-v[2].y)*sign,4*(v[1].y-v[0].y)*sign,0);
    X_scan_Plane dy=x_scan_plane(v,-4*(v[2].x-v[1].x)*sign,
        -4*(v[0].x-v[2].x)*sign,-4*(v[1].x-v[0].x)*sign,0);
    X_scan_Plane row=x_scan_plane(v,(uint32_t)(x_texture_edge(&v[1],&v[2],minx,miny)*sign),
        (uint32_t)(x_texture_edge(&v[2],&v[0],minx,miny)*sign),
        (uint32_t)(x_texture_edge(&v[0],&v[1],minx,miny)*sign),total/2u);
    if(total<=256u){
        total<<=8;
        x_raster_scale(&dx); x_raster_scale(&dy); x_raster_scale(&row);
    }
    const uint32_t inv=x_raster_inv(total);
    uint32_t last=0;
    for(int32_t y=miny;y<=maxy;y++){
        X_scan_Plane p=row;
        int32_t x=minx;
        while(x<=maxx && ((p.w0|p.w1|p.w2)&0x80000000u)){
            p.w0+=dx.w0; p.w1+=dx.w1; p.w2+=dx.w2; ++x;
        }
        if(x<=maxx){
            uint32_t skip=(uint32_t)(x-minx);
            p.u+=skip*dx.u; p.v+=skip*dx.v;
            p.r+=skip*dx.r; p.g+=skip*dx.g; p.b+=skip*dx.b;
            do {
                uint32_t u=x_raster_q(p.u,inv),tv=x_raster_q(p.v,inv);
                /* Read both words live, including when the target overlaps texture data. */
                uint32_t word=xbox_vram_pixel((t->page_x+(u>>2))&1023u,t->page_y+tv);
                uint16_t tex=xbox_vram_pixel(t->clut_x+((word>>((u&3)*4))&15),t->clut_y);
                if(!tex) ++out.transparent;
                else {
                    last=x_texture_modulate(tex,x_raster_q(p.r,inv),x_raster_q(p.g,inv),x_raster_q(p.b,inv));
                    xbox_texture_vram_write555(x,y,(uint16_t)last);
                    if(!out.pixels && !x_write_gpu.wrote_pixels){
                        x_write_gpu.first_x=(uint32_t)x; x_write_gpu.first_y=(uint32_t)y;
                    }
                    x_write_gpu.last_x=(uint32_t)x; x_write_gpu.last_y=(uint32_t)y;
                    ++out.pixels;
                }
                x_scan_step(&p,&dx);
            }while(++x<=maxx && !((p.w0|p.w1|p.w2)&0x80000000u));
        }
        x_scan_step(&row,&dy);
    }
    if(out.pixels){ x_write_gpu.last_rgb555=last; x_write_gpu.wrote_pixels=1; }
    ++x_scan_fast_triangles;
    x_raster_samples+=out.pixels+out.transparent;
    x_scan_fast_samples+=out.pixels+out.transparent;
    return out;
}
