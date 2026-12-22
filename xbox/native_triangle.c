#include "scan_raster.h"
/* Xbox_gpu pixel-identical incremental raster edges, isolated copy of Xbox_triangle. */
#include "triangle_triangle.h"
#include <limits.h>
static int16_t x_triangle_s16(uint32_t x) {return (int16_t)(uint16_t)x;}
static void x_triangle_vertex(Xbox_triangle_Vertex *v,uint32_t color,uint32_t xy) {
    v->x=x_triangle_s16(xy);v->y=x_triangle_s16(xy>>16);
    v->r=(uint8_t)color;v->g=(uint8_t)(color>>8);v->b=(uint8_t)(color>>16);
}
int xbox_triangle_decode_g3(const uint32_t *words,uint32_t count,Xbox_triangle_G3 *out){
    Xbox_triangle_G3 value={0};
    if(!words || !out || count<6 || (words[0]>>24)!=0x30u) return 0;
    value.opcode=0x30u;
    x_triangle_vertex(&value.v[0],words[0],words[1]);
    x_triangle_vertex(&value.v[1],words[2],words[3]);
    x_triangle_vertex(&value.v[2],words[4],words[5]);
    *out=value; return 1;
}
/* Signed cross product of edges with doubled coordinates and a point at
 * pixel centre (x+0.5,y+0.5); all arithmetic uses signed 64 bits. */
static int64_t x_triangle_edge(const Xbox_triangle_Vertex *a,const Xbox_triangle_Vertex *b,
                         int32_t x,int32_t y) {
    int64_t px=(int64_t)x*2+1, py=(int64_t)y*2+1;
    int64_t ax=(int64_t)a->x*2,ay=(int64_t)a->y*2;
    int64_t bx=(int64_t)b->x*2,by=(int64_t)b->y*2;
    return (px-ax)*(by-ay)-(py-ay)*(bx-ax);
}
static int64_t x_triangle_area(const Xbox_triangle_Vertex *a,const Xbox_triangle_Vertex *b,const Xbox_triangle_Vertex *c) {
    return ((int64_t)b->x-a->x)*((int64_t)c->y-a->y)
          -((int64_t)b->y-a->y)*((int64_t)c->x-a->x);
}
static uint8_t x_triangle_color(int64_t a,uint8_t ca,int64_t b,uint8_t cb,
                         int64_t c,uint8_t cc,int64_t total){
    int64_t value=(a*ca+b*cb+c*cc+total/2)/total;
    return (uint8_t)(value>255?255:value<0?0:value);
}
Xbox_triangle_Stats xbox_triangle_raster_g3(const Xbox_triangle_G3 *tri,
    int32_t cx0,int32_t cy0,int32_t cx1,int32_t cy1,
    int32_t offset_x,int32_t offset_y,Xbox_triangle_PixelFn pixel,void *ctx) {
    Xbox_triangle_Stats s={0,0,0,0,0};Xbox_triangle_Vertex v[3];
    int32_t minx,maxx,miny,maxy,x,y;int i;
    int64_t area,sign,total,w0,w1,w2;
    if(!tri || !pixel || tri->opcode!=0x30u ||
       cx0<0 || cy0<0 || cx1>1023 || cy1>511 || cx0>cx1 || cy0>cy1 ||
       offset_x < -1024 || offset_x>1023 || offset_y < -512 || offset_y>511) {
        s.unsupported=1;return s;
    }
    for(i=0;i<3;++i){
        int32_t ox=(int32_t)tri->v[i].x+offset_x;
        int32_t oy=(int32_t)tri->v[i].y+offset_y;
        if(ox<INT16_MIN || ox>INT16_MAX || oy<INT16_MIN || oy>INT16_MAX){
            s.unsupported=1;return s;
        }
        v[i]=tri->v[i];
        v[i].x=(int16_t)ox;
        v[i].y=(int16_t)oy;
    }
    area=x_triangle_area(&v[0],&v[1],&v[2]);
    if(!area){s.degenerate=1;return s;}
    sign=area<0?1:-1;total=(area<0?-area:area)*4;
    minx=maxx=v[0].x;miny=maxy=v[0].y;
    for(i=1;i<3;++i){
        if(v[i].x<minx)minx=v[i].x;
        if(v[i].x>maxx)maxx=v[i].x;
        if(v[i].y<miny)miny=v[i].y;
        if(v[i].y>maxy)maxy=v[i].y;
    }
    if(minx<cx0){minx=cx0;s.clipped=1;}if(miny<cy0){miny=cy0;s.clipped=1;}
    if(maxx>cx1){maxx=cx1;s.clipped=1;}if(maxy>cy1){maxy=cy1;s.clipped=1;}
    s.accepted=1;
    if(minx>maxx || miny>maxy)return s;
    /* Conservative per-triangle pixel cap: prevents any unbounded import
       preview work even for malformed draw coordinates. */
    if((uint64_t)(maxx-minx+1)*(uint64_t)(maxy-miny+1)>1024u*512u){
        s.unsupported=1;s.accepted=0;return s;
    }
    /* Bounded edges fit signed 32 bits throughout the clipped box.
       Inside it, covered weights sum to d and 255.5*d fits uint32_t.
       A convex row has at most one run of covered samples. */
    if(total<=16777216 && maxx-minx<=2048 && maxy-miny<=2048){
        for(i=0;i<3;i++)
            if(v[i].x<maxx-2048 || v[i].x>minx+2048 ||
               v[i].y<maxy-2048 || v[i].y>miny+2048)goto wide;
        uint32_t d=(uint32_t)total,inv=UINT32_MAX/d;
        uint32_t row[3],dx[3],dy[3];
        for(i=0;i<3;i++){
            Xbox_triangle_Vertex *a=&v[(i+1)%3],*b=&v[(i+2)%3];
            row[i]=(uint32_t)(x_triangle_edge(a,b,minx,miny)*sign);
            dx[i]=(uint32_t)(4*(b->y-a->y)*sign);
            dy[i]=(uint32_t)(-4*(b->x-a->x)*sign);
        }
        for(y=miny;y<=maxy;y++){
            uint32_t a=row[0],b=row[1],c=row[2];
            x=minx;
            while(x<=maxx && ((a|b|c)>>31)){
                a+=dx[0];b+=dx[1];c+=dx[2];++x;
            }
            while(x<=maxx && !((a|b|c)>>31)){
#define CHANNEL_live(k) x_scan_quotient(a*v[0].k+b*v[1].k+c*v[2].k+d/2,d,inv)
                uint32_t rgb=(CHANNEL_live(r)<<16)|(CHANNEL_live(g)<<8)|CHANNEL_live(b);
#undef CHANNEL_live
                pixel(ctx,x,y,rgb);++s.drawn_pixels;
                a+=dx[0];b+=dx[1];c+=dx[2];++x;
            }
            for(i=0;i<3;i++)row[i]+=dy[i];
        }
        return s;
    }
wide:
    /* Xbox_gpu: exact edge stepping. A pixel right changes x_triangle_edge by
       4*(by-ay); a pixel down by -4*(bx-ax). Work in signed 64 bits
       and keep the SAME edge tests and colour division as Xbox_timing. */
    {
        int64_t row0=x_triangle_edge(&v[1],&v[2],minx,miny)*sign;
        int64_t row1=x_triangle_edge(&v[2],&v[0],minx,miny)*sign;
        int64_t row2=x_triangle_edge(&v[0],&v[1],minx,miny)*sign;
        const int64_t dx0=(int64_t)4*(v[2].y-v[1].y)*sign;
        const int64_t dx1=(int64_t)4*(v[0].y-v[2].y)*sign;
        const int64_t dx2=(int64_t)4*(v[1].y-v[0].y)*sign;
        const int64_t dy0=-(int64_t)4*(v[2].x-v[1].x)*sign;
        const int64_t dy1=-(int64_t)4*(v[0].x-v[2].x)*sign;
        const int64_t dy2=-(int64_t)4*(v[1].x-v[0].x)*sign;
        for (y=miny;y<=maxy;++y) {
            w0=row0;w1=row1;w2=row2;
            for (x=minx;x<=maxx;++x) {
                if (w0>=0 && w1>=0 && w2>=0) {
                    uint32_t rgb=((uint32_t)x_triangle_color(w0,v[0].r,w1,v[1].r,w2,v[2].r,total)<<16)
                      |((uint32_t)x_triangle_color(w0,v[0].g,w1,v[1].g,w2,v[2].g,total)<<8)
                      |x_triangle_color(w0,v[0].b,w1,v[1].b,w2,v[2].b,total);
                    pixel(ctx,x,y,rgb);++s.drawn_pixels;
                }
                w0+=dx0;w1+=dx1;w2+=dx2;
            }
            row0+=dy0;row1+=dy1;row2+=dy2;
        }
    }
    return s;
}
void xbox_triangle_preview_pixel(void *ctx,int32_t x,int32_t y,uint32_t rgb){
    Xbox_triangle_Backbuffer *d=(Xbox_triangle_Backbuffer*)ctx;
    int32_t base_x,base_y,xx,yy;
    if(!d || !d->data || d->scale<1 || d->scale>16 ||
       d->width>4096 || d->height>4096 || d->pitch<(uint64_t)d->width*4u)return;
    base_x=d->origin_x+(x-d->min_source_x)*d->scale;
    base_y=d->origin_y+(y-d->min_source_y)*d->scale;
    for(yy=0;yy<d->scale;++yy){
        int32_t dy=base_y+yy;
        if(dy<0 || (uint32_t)dy>=d->height)continue;
        for(xx=0;xx<d->scale;++xx){
            int32_t dx=base_x+xx;
            if(dx>=0 && (uint32_t)dx<d->width)
                ((uint32_t*)(void*)(d->data+(size_t)dy*d->pitch))[dx]=rgb;
        }
    }
}
void xbox_triangle_clear_backbuffer(Xbox_triangle_Backbuffer *d,uint32_t rgb){
    uint32_t y,x;
    if(!d || !d->data || d->width>4096 || d->height>4096 ||
       d->pitch<(uint64_t)d->width*4u)return;
    for(y=0;y<d->height;++y){
        uint32_t *p=(uint32_t*)(void*)(d->data+(size_t)y*d->pitch);
        for(x=0;x<d->width;++x)p[x]=rgb;
    }
}
