#pragma once
#include <stdint.h>
uint32_t x_live_f4_count(void);
/* Five guest words, eight local words. Copy XY backwards before writing
 * the duplicated colours, preserving the v1-v2 diagonal of G4. */
static inline void x_live_expand_f4(uint32_t *w){
    uint32_t rgb=w[0]&0xffffffu;
    for(unsigned i=3;i>0;--i){
        w[2*i+1]=w[i+1];
        w[2*i]=rgb;
    }
    w[0]=0x38000000u|rgb;
}
