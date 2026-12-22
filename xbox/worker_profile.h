#ifndef XBOX_worker_PROFILE_H
#define XBOX_worker_PROFILE_H
#include "timing_gpu_profile.h"
#include "primitive_prim.h"
#include "status_gpustat.h"

/* Reset at a parked resume and consumed at the next park. No per-pixel timer. */
typedef struct {
    uint64_t gt3, gt4, blend;
    uint32_t tex4, tex8, tex15;
    uint32_t stack, primitive, scratch, gp1, other;
} X_worker_Detail;
extern volatile uint32_t x_worker_enabled;
extern X_worker_Detail x_worker_live;

static inline void x_worker_fallback(uint64_t a, uint64_t n) {
    if (a >= SPYRO_STACK_BASE && a < SPYRO_STACK_BASE + SPYRO_STACK_LIMIT)
        ++x_worker_live.stack;
    else if (a >= XBOX_primitive_PRIM_BASE && a < XBOX_primitive_PRIM_END)
        ++x_worker_live.primitive;
    else if (a >= 0x1f800000u && a < 0x1f800400u)
        ++x_worker_live.scratch;
    else if (n == 4 && (a == XBOX_status_GPUSTAT_ADDR || a == 0x9f801814u || a == 0xbf801814u))
        ++x_worker_live.gp1;
    else
        ++x_worker_live.other;
}
static inline void x_worker_samples(uint32_t depth, uint32_t count) {
    if (!depth) x_worker_live.tex4 += count;
    else if (depth == 1) x_worker_live.tex8 += count;
    else x_worker_live.tex15 += count;
}
#endif
