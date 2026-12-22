#ifndef XBOX_scan_RASTER_H
#define XBOX_scan_RASTER_H
#include <stdint.h>
extern volatile uint32_t x_scan_fast;
extern uint32_t x_scan_fast_triangles, x_scan_wide_triangles, x_scan_fast_samples;

/* m=floor((2^32-1)/d). For any uint32 n, the high half of n*m
 * underestimates floor(n/d) by at most one, including power-of-two d.
 * q*d <= n, so the remainder test is exact without overflow. */
static inline uint32_t x_scan_quotient(uint32_t n,uint32_t d,uint32_t m) {
    uint32_t q=(uint32_t)(((uint64_t)n*m)>>32);
    return q+(n-q*d>=d);
}
#endif
