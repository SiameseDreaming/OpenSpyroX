#pragma once
#include "direct_direct.h"
/* The worker owns attached memory until it parks. Only the canonical
 * module layout qualifies. All other cases use generated scalar accesses. */
static inline uint8_t *span_live(uint32_t base,uint32_t off,uint32_t n){
    SpyroMemory *owner=x_direct_memory;
    if(base!=SPYRO_MODULE_BASE || !owner || !owner->module ||
       off>=SPYRO_MODULE_LIMIT || n>SPYRO_MODULE_LIMIT-off ||
       off>owner->module_size || n>owner->module_size-off)return NULL;
    return owner->module+off;
}
/* Already-decoded XA stereo pairs only. Leave sector transitions, partial
 * reads, phase, interpolation, mute, routing and EOF to the translated CD. */
static inline int advance_live(uint8_t *xa){
    if(!xa)return 0;
    uint32_t pos,count;
    __builtin_memcpy(&pos,xa+16140,4);
    __builtin_memcpy(&count,xa+16136,4);
    if(pos>=count || count>4032)return 0;
    uint8_t *pair=xa+pos*4;
    ++pos;
    __builtin_memcpy(xa+16140,&pos,4);
    for(unsigned ch=0;ch<2;ch++){
        uint8_t *h=xa+16164+8*ch;
        uint32_t a;
        uint16_t b;
        __builtin_memcpy(&a,h+2,4);
        __builtin_memcpy(&b,h+6,2);
        __builtin_memcpy(h,&a,4);
        __builtin_memcpy(h+4,&b,2);
        __builtin_memcpy(h+6,pair+ch*2,2);
    }
#ifndef X_live_LEAN
    x_direct_module_hits+=19;
#endif
    return 1;
}
