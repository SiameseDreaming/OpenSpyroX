#ifndef XBOX_quad_FT4_H
#define XBOX_quad_FT4_H
#include <stdint.h>
uint32_t xbox_quad_ft4_count(void);
/* Expand a validated nine-word FT4 in a private twelve-word slot.
 * Work backwards so unread XY/UV pairs (including CLUT and TPage)
 * survive. Guest storage and the guest packet length stay unchanged. */
static inline void x_quad_expand_ft4(uint32_t w[12]){
    uint32_t rgb=w[0]&0xffffffu;
    for(unsigned i=3;i>0;--i){
        w[3*i+2]=w[2*i+2];
        w[3*i+1]=w[2*i+1];
        w[3*i]=rgb;
    }
    w[0]=(w[0]&0x02000000u)|0x3c000000u|rgb;
}
#endif
