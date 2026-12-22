#pragma once
#include "timing_gpu_profile.h"
typedef struct { uint32_t calls[4], cycles[4]; } X_gte_Gte;
extern X_gte_Gte x_gte_gte;
extern volatile uint32_t x_gte_profile;
extern uint32_t x_gte_depth;
/* Attribute nested helpers to the outermost selected command only. */
static inline uint64_t x_gte_enter(unsigned group) {
    if (!x_gte_profile || x_gte_depth++) return 0;
    ++x_gte_gte.calls[group];
    return xbox_timing_read_tsc();
}
static inline void x_gte_leave(unsigned group, uint64_t start) {
    if (x_gte_profile && !--x_gte_depth)
        x_gte_gte.cycles[group]+=(uint32_t)(xbox_timing_read_tsc()-start);
}
