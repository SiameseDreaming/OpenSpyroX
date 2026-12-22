#include "timing_gpu_profile.h"
static Xbox_timing_GpuProfile x_timing_gpu;
void xbox_timing_gpu_profile_reset(void) {
    x_timing_gpu.cycles = x_timing_gpu.longest_cycles = 0u;
    x_timing_gpu.calls = 0u;
}
void xbox_timing_gpu_profile_add(uint64_t elapsed_cycles) {
    /* One sample per real Draw_PushPrim call, including rejected packets. */
    x_timing_gpu.cycles += elapsed_cycles;
    if (elapsed_cycles > x_timing_gpu.longest_cycles)
        x_timing_gpu.longest_cycles = elapsed_cycles;
    ++x_timing_gpu.calls;
}
Xbox_timing_GpuProfile xbox_timing_gpu_profile_snapshot(void) { return x_timing_gpu; }
