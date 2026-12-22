#pragma once
#include <stdint.h>
/* DRAWENV bytes 24..27 are isbg, red, green, blue. */
static inline uint32_t x_live_rgb(uint32_t word){
    return (word&255u)?((word&0xff00u)<<8)|((word>>8)&0xff00u)|(word>>24):0;
}
extern uint32_t x_live_bg_rgb,x_live_colored;
void x_live_background(uint32_t word);
