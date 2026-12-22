#pragma once
#include <stdint.h>
/* 256 < d <= 65536. For covered points, 0 <= n < 256*d.
 * Rounding 2^40/d up adds < n/2^40 < 1/d to n/d. This cannot
 * cross the next integer. Products fit in 64 bits. */
static inline uint32_t x_raster_inv(uint32_t d){
#if defined(__i386__) || defined(__x86_64__)
    /* EDX:EAX = 2^40 - 1. The high word 255 is below d, so DIV fits. */
    uint32_t q,rem;
    __asm__("divl %4" : "=a"(q),"=d"(rem) : "0"(UINT32_MAX),"1"(255u),"rm"(d) : "cc");
    return q+1u;
#else
    return (uint32_t)(((UINT64_C(1)<<40)-1)/d)+1u;
#endif
}
static inline uint32_t x_raster_q(uint32_t n,uint32_t inv){
    return (uint32_t)(((uint64_t)n*inv)>>40);
}
