#pragma once
#include <stdint.h>
/* Validated 768-word rows at VRAM origin, 512 RGB pixels per row.
 * Access only while the worker is parked. */
extern uint32_t x_live_uploads;
const uint16_t *x_live_logo_source(void);
int x_live_present_logo(void);
static inline int x_live_logo_rect(unsigned x,unsigned y,unsigned w,unsigned h){
    return !x && !y && w==768 && h==240;
}
/* Convert pairs into opaque ARGB. Traverse in Morton order for sequential
 * writes to the write-combined texture allocation. Last tile row ends at 239. */
static inline void x_live_swizzle(const uint16_t *src,uint32_t *dst){
    static const uint8_t compact[16]={0,1,0,1,2,3,2,3,0,1,0,1,2,3,2,3};
    for(unsigned block=0;block<512;block++){
        unsigned xbase=(compact[block&15]+4*compact[(block>>4)&15]+16*(block>>8))*16;
        unsigned ybase=(compact[(block>>1)&15]+4*compact[(block>>5)&15])*16;
        if(ybase>=240)continue;
        for(unsigned i=0;i<256;i+=2){
            unsigned y=ybase+compact[(i>>1)&15]+4*compact[i>>5];
            unsigned x=xbase+compact[i&15]+4*compact[i>>4];
            const uint8_t *p=(const uint8_t *)(src+y*1024)+3*x;
            dst[block*256+i]=0xff000000u|((uint32_t)p[0]<<16)|((uint32_t)p[1]<<8)|p[2];
            dst[block*256+i+1]=0xff000000u|((uint32_t)p[3]<<16)|((uint32_t)p[4]<<8)|p[5];
        }
    }
}
