#pragma once
#include <stdint.h>
extern uint32_t x_live_f3[4];
/* Expand four validated GP0(22h) words in a private six-word slot. */
static inline void x_live_expand_f3(uint32_t *w){
    uint32_t rgb=w[0]&0xffffffu;
    w[5]=w[3];w[4]=rgb;
    w[3]=w[2];w[2]=rgb;
    w[0]=0x32000000u|rgb;
}
