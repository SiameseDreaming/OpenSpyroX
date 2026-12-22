#ifndef OPENSPYROX_XBOX_TIMING_GPU_PROFILE_H
#define OPENSPYROX_XBOX_TIMING_GPU_PROFILE_H
#include <stdint.h>
/* Worker-only writes; UI reads only while guest is parked/joined. */
typedef struct Xbox_timing_GpuProfile {
    uint64_t cycles;
    uint64_t longest_cycles;
    uint32_t calls;
} Xbox_timing_GpuProfile;
void xbox_timing_gpu_profile_reset(void);
void xbox_timing_gpu_profile_add(uint64_t elapsed_cycles);
Xbox_timing_GpuProfile xbox_timing_gpu_profile_snapshot(void);
/* Xbox CPU has a fixed 733 MHz clock. RDTSC reports CPU cycles;
   this is an estimate of wall time, not NV2A hardware GPU time. */
static inline uint64_t xbox_timing_read_tsc(void) {
#if defined(__i386__) || defined(__x86_64__)
    uint32_t lo, hi;
    __asm__ __volatile__("rdtsc" : "=a"(lo), "=d"(hi));
    return ((uint64_t)hi << 32) | lo;
#else
    return 0u;
#endif
}
#endif
