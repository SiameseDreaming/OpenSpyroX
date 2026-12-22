#pragma once
#include <stdint.h>
extern uint32_t x_live_ft3;
/* Validated GP0(26h), seven words in a private slot with room for nine.
 * Preserve both upper UV halves (CLUT and TPage) and the final UV word. */
static inline void x_live_expand_ft3(uint32_t w[9]){
    uint32_t rgb=w[0]&0xffffffu;
    w[8]=w[6];w[7]=w[5];w[6]=rgb;
    w[5]=w[4];w[4]=w[3];w[3]=rgb;
    w[0]=0x36000000u|rgb;
}
