#pragma once
#include <stdint.h>
#include "platform_tour.h"

/* Camera subset of theMagicalKarp's open-spyro #321, commit 76daa38c.
 * Specialize interp_lerp and interp_lerp_angle to t=1/2. Subtraction
 * is widened before testing a cut. Angles take the shorter 12-bit arc. */
static inline int delta_stats(int32_t a,int32_t b){
    unsigned d=((uint32_t)b-(uint32_t)a)&4095u;
    return d>=2048u?(int)d-4096:(int)d;
}
static inline uint32_t move_stats(const TourKey_live *a,const TourKey_live *b){
    uint32_t m=0;
    for(unsigned i=0;i<3;i++){
        int64_t d=(int64_t)b->xyz[i]-a->xyz[i];
        uint32_t v=(uint32_t)(d<0?-d:d);
        if(v>m)m=v;
    }
    return m;
}
static inline int midpoint_stats(const TourKey_live *prev,const TourKey_live *a,
                              const TourKey_live *b,TourKey_live *mid){
    uint32_t move=move_stats(a,b);
    if(move>4096 || (move>512 && (!prev || move>4ull*move_stats(prev,a))))return 0;
    int changed=0;
    TourKey_live out;
    for(unsigned i=0;i<3;i++){
        int d=delta_stats(a->angles[i],b->angles[i]);
        if(d>768 || d< -768)return 0;
        int32_t dist=b->xyz[i]-a->xyz[i];
        out.xyz[i]=a->xyz[i]+dist/2;
        out.angles[i]=((int)((uint32_t)a->angles[i]&4095u)+d/2+4096)&4095;
        changed|=dist/2!=0 || d/2!=0;
    }
    if(!changed)return 0;
    *mid=out;
    return 1;
}
