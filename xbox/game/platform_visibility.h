#pragma once
#include <stdint.h>
#include "platform_view.h"
extern unsigned guard_frame,retained_frame;
/* Use exactly the decoder's signed XY, drawing offset and inclusive area.
 * Leave a guest pixel outside even the far edge. A common separating
 * plane rejects both triangles of a quad, even a folded one. */
static inline int separated_live(const uint32_t *r,unsigned n,unsigned stride){
    if(r[6]>=r[8] || r[7]>=r[9] || r[8]>=1024 || r[9]>=512 ||
       r[10]+1024u>=2048u || r[11]+512u>=1024u)return 0;
    int ox=(int32_t)r[10],oy=(int32_t)r[11];
    int left=(int)r[6]-ox-1,right=(int)r[8]-ox+2;
    int extra=margin_live(r[8]-r[6]+1);
    left-=extra;right+=extra;
    int top=(int)r[7]-oy-1,bottom=(int)r[9]-oy+2;
    /* Most packets have a visible first corner. Two unsigned range
     * checks rule out every common separating plane at once. */
    int x0=(int16_t)r[21],y0=(int16_t)(r[21]>>16);
    if((unsigned)(x0-left)<=(unsigned)(right-left) &&
       (unsigned)(y0-top)<=(unsigned)(bottom-top))return 0;
    unsigned mask=(x0<left)|((x0>right)<<1)|((y0<top)<<2)|((y0>bottom)<<3);
    for(unsigned k=1;k<n && mask;k++){
        uint32_t xy=r[21+stride*k];
        int x=(int16_t)xy,y=(int16_t)(xy>>16);
        mask&=(x<left)|((x>right)<<1)|((y<top)<<2)|((y>bottom)<<3);
    }
    /* A rejected endpoint can still be visible in the intermediate
     * view. Revisit only horizontal rejects, in both atlas and mesh. */
    if(guard_frame && (mask&3) && !(mask&12)){
        for(unsigned k=0;k<n;k++){
            int x=(int16_t)r[21+stride*k];
            if((mask&1)?x>=left-80:x<=right+80){
                ++retained_frame;
                return 0;
            }
        }
    }
    return mask!=0;
}

static inline int outside_live(const uint32_t *r,unsigned n){
    return separated_live(r,n,3);
}
/* This is a presentation-only decision, after the CPU has validated
 * the packet and handled all PS1 VRAM effects. A conservative one-pixel
 * guard also covers the maximum half-pixel precision correction. */
static inline unsigned hidden_live(const uint32_t *r){
    unsigned op=r[5];
    if((op!=0x30 && op!=0x38) || r[17] || r[18] || r[20]>>24!=op)return 0;
    unsigned n=op==0x38?4:3;
    if(r[4]!=2*n || !separated_live(r,n,2))return 0;
    return n==4?6:3;
}
