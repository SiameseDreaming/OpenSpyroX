#include "platform_line.h"
#include "platform_decode.h"
#include <stddef.h>
#include "platform_view.h"

/* Use the same rounded quotients as Xbox_debug. Never multiply by a
 * rounded reciprocal. The bounded indices come from the channel masks. */
#define CHANNELS(n,d) ((n)+0)/(d), ((n)+1)/(d), ((n)+2)/(d), ((n)+3)/(d), ((n)+4)/(d), ((n)+5)/(d), ((n)+6)/(d), ((n)+7)/(d), ((n)+8)/(d), ((n)+9)/(d), ((n)+10)/(d), ((n)+11)/(d), ((n)+12)/(d), ((n)+13)/(d), ((n)+14)/(d), ((n)+15)/(d)
static const float rgb8[256]={
    CHANNELS(0,255.f), CHANNELS(16,255.f), CHANNELS(32,255.f), CHANNELS(48,255.f),
    CHANNELS(64,255.f), CHANNELS(80,255.f), CHANNELS(96,255.f), CHANNELS(112,255.f),
    CHANNELS(128,255.f), CHANNELS(144,255.f), CHANNELS(160,255.f), CHANNELS(176,255.f),
    CHANNELS(192,255.f), CHANNELS(208,255.f), CHANNELS(224,255.f), CHANNELS(240,255.f)
};
static const float fade5[32]={CHANNELS(0,31.f),CHANNELS(16,31.f)};
#undef CHANNELS

static int32_t s16(uint32_t value) {
    return (int32_t)(value & 0x7fffu) - (int32_t)(value & 0x8000u);
}
static int32_t s32(uint32_t value) {
    if(value <= 0x7fffffffu)return (int32_t)value;
    return -(int32_t)(~value) - 1;
}
uint32_t decode_batch_live(const uint32_t r[32], X_capture_Vertex *dst,
                              uint32_t cap, X_capture_DecodeStats *st,X_live_Viewport *viewport) {
    uint32_t op,n,i,vt=0;
    int32_t x0,y0,x1,y1,ox,oy;
    uint32_t rawxy[4]={0},rawrgb[4]={0};

    if(!r || !dst || !st)return 0;
    n=r[4];op=r[5];
    if(op==0x2au){
        if(n!=5u){++st->invalid;return 0;}
        if(r[19]>3u){++st->invalid;return 0;}
        if(r[19]!=1u && r[19]!=2u){++st->alpha_skipped;return 0;}
        vt=4;
    }else if((op==0x40u && n==3u) || (op==0x50u && n==4u))vt=4;
    else if(op==0x20u && n==4u)vt=3;
    else if(op==0x32u && n==6u){
        if(r[19]>3u){++st->invalid;return 0;}
        vt=3;
    }else if(op==0x30u && n==6u)vt=3;
    else if((op==0x34u || op==0x36u) && n==9u)vt=3;
    else if((op==0x38u || op==0x3au) && n==8u){
        if(op==0x3au && r[19]>3u){++st->invalid;return 0;}
        vt=4;
    }
    else if((op==0x3cu || op==0x3eu) && n==12u)vt=4;
    else {++st->unsupported;return 0;}
    if((r[20]>>24)!=op || r[17] || r[18]){++st->invalid;return 0;}
    x0=(int32_t)r[6];y0=(int32_t)r[7];x1=(int32_t)r[8];y1=(int32_t)r[9];
    if(x0<0 || y0<0 || x1<=x0 || y1<=y0 || x1>=1024 || y1>=512) {
        ++st->invalid;return 0;
    }
    ox=s32(r[10]);oy=s32(r[11]);
    if(ox < -1024 || ox > 1023 || oy < -512 || oy > 511){++st->invalid;return 0;}
    int extra=margin_live(x1-x0+1);
    x0-=extra;x1+=extra;
    if(cap < (vt==3u?3u:6u)){++st->overflow;return 0;}
    if(op==0x40u || op==0x50u){
        X_live_Line l;
        if(!x_live_line(&l,r[21],r[op==0x50u?23:22],ox,oy)){++st->invalid;return 0;}
        /* Expand the visible line along its minor axis to one guest pixel.
         * Use a degenerate quad for a completely clipped line. */
        unsigned steps=l.dx>=-l.dy?l.dx:-l.dy,first=0,last=0,i_step=0;
        int ax=x0,ay=y0,bx=x0,by=y0,visible=0;
        do{
            unsigned k=i_step++;
            if(l.x<x0 || l.x>x1 || l.y<y0 || l.y>y1)continue;
            if(!visible){ax=l.x;ay=l.y;visible=1;first=k;}
            last=k;
            bx=l.x;by=l.y;
        }while(x_live_step(&l));
        for(i=0;i<4;i++){
            int x=i&2?bx:ax,y=i&2?by:ay;
            if(visible){
                if(l.dx>=-l.dy){x+=((i&2)!=0)==(l.sx>0);y+=i&1;}
                else{y+=((i&2)!=0)==(l.sy>0);x+=i&1;}
            }
            rawxy[i]=(uint16_t)(x-ox)|((uint32_t)(uint16_t)(y-oy)<<16);
            rawrgb[i]=op==0x50u?x_live_color(r[20],r[22],i&2?last:first,steps):r[20];
        }
    }
    unsigned width=(unsigned)(x1-x0+1),height=(unsigned)(y1-y0+1);
    if(viewport->width!=width || viewport->height!=height){
        viewport->width=width;viewport->height=height;
        viewport->sx=640.f/(float)width;
        viewport->sy=480.f/(float)height;
    }
    const float scale_x=viewport->sx,scale_y=viewport->sy;
    const unsigned line=op==0x40u || op==0x50u;
    const unsigned flat=op==0x20u || op==0x2au;
    const unsigned stride=flat?1u:((op&4u)?3u:2u);
    for(i=0;i<vt;++i){
        uint32_t xy=line?rawxy[i]:r[21+i*stride];
        uint32_t rgb=line?rawrgb[i]:r[flat?20:20+i*stride];
        X_capture_Vertex *vertex=dst+(i==3?5:i);
        float sx=(float)(s16(xy&0xffffu)+ox-x0)*
            scale_x;
        float sy=(float)(s16(xy>>16)+oy-y0)*
            scale_y;
        vertex->position[0]=sx*(2.0f/640.0f)-1.0f;
        vertex->position[1]=1.0f-sy*(2.0f/480.0f);
        vertex->position[2]=1.0f;
        if(op==0x2au){
            for(unsigned c=0;c<3;c++)
                vertex->color[c]=fade5[(rgb>>(8*c+3))&31u];
        }else{
            vertex->color[0]=rgb8[rgb&255u];
            vertex->color[1]=rgb8[(rgb>>8)&255u];
            vertex->color[2]=rgb8[(rgb>>16)&255u];
        }
        vertex->color[3]=1.0f;
    }
    if(vt==4u){dst[3]=dst[1];dst[4]=dst[2];}
    ++st->accepted;
    st->emitted+=(vt==3u?3u:6u);
    return vt==3u?3u:6u;
}

uint32_t xbox_capture_decode_record(const uint32_t r[32],X_capture_Vertex *dst,uint32_t cap,X_capture_DecodeStats *st){
    X_live_Viewport viewport={0};
    return decode_batch_live(r,dst,cap,st,&viewport);
}
