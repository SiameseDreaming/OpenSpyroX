#pragma once
#include <stdint.h>
#include <limits.h>
extern uint32_t x_live_lines;
typedef struct {int x,y,tx,ty,dx,dy,sx,sy,err;} X_live_Line;
static inline int x_live_line(X_live_Line *l,uint32_t a,uint32_t b,int ox,int oy){
    if(ox < -1024 || ox>1023 || oy < -512 || oy>511)return 0;
    l->x=(int16_t)a+ox; l->y=(int16_t)(a>>16)+oy;
    l->tx=(int16_t)b+ox; l->ty=(int16_t)(b>>16)+oy;
    if(l->x<INT16_MIN || l->y<INT16_MIN || l->tx<INT16_MIN || l->ty<INT16_MIN ||
       l->x>INT16_MAX || l->y>INT16_MAX || l->tx>INT16_MAX || l->ty>INT16_MAX)return 0;
    l->sx=l->tx>l->x?1:-1;l->sy=l->ty>l->y?1:-1;
    l->dx=(l->tx-l->x)*l->sx;l->dy=(l->y-l->ty)*l->sy;
    l->err=l->dx+l->dy;
    return 1;
}
/* Endpoint inclusive, at most 65536 samples with signed 16-bit coordinates. */
static inline int x_live_step(X_live_Line *l){
    if(l->x==l->tx && l->y==l->ty)return 0;
    int twice=l->err*2;
    if(twice>=l->dy){l->err+=l->dy;l->x+=l->sx;}
    if(twice<=l->dx){l->err+=l->dx;l->y+=l->sy;}
    return 1;
}
/* Interpolate in original segment coordinates, including clipped steps. */
static inline uint32_t x_live_color(uint32_t a,uint32_t b,unsigned i,unsigned n){
    if(!n || !i)return a;
    if(i==n)return b;
    uint32_t rgb=0;
    for(unsigned c=0;c<24;c+=8)
        rgb|=((((a>>c)&255u)*(n-i)+((b>>c)&255u)*i+n/2)/n)<<c;
    return rgb;
}
