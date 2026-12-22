#ifndef OPENSPYROX_XBOX_GAME_PLATFORM_PROFILER_H
#define OPENSPYROX_XBOX_GAME_PLATFORM_PROFILER_H
#include <stdint.h>
/* All counters are written ONLY on the game worker and read ONLY at a parked VSync. */
enum {
    X_wrapped_FILE_IO=0, X_wrapped_VRAM_TRANSFER, X_wrapped_PAD_POLL,
    X_wrapped_OVERLAY, X_wrapped_CAPTURE, X_wrapped_DRAW_STATE, X_wrapped_CATEGORY_COUNT
};
#define X_wrapped_CYCLES_PER_MS 733333ull
#define X_wrapped_PROFILE_VERSION 1u
typedef struct {
    uint64_t cycles[X_wrapped_CATEGORY_COUNT];
    uint32_t calls[X_wrapped_CATEGORY_COUNT];
} Xbox_wrapped_Profile;
typedef struct {
    uint32_t tenths[X_wrapped_CATEGORY_COUNT];
    uint32_t calls[X_wrapped_CATEGORY_COUNT];
    uint32_t unattributed_tenths;
    uint32_t overbudget_tenths;
} Xbox_wrapped_Interval;
void xbox_wrapped_profiler_reset(void);
void xbox_wrapped_profiler_add(unsigned category, uint64_t elapsed_cycles);
Xbox_wrapped_Profile xbox_wrapped_profiler_snapshot(void);
Xbox_wrapped_Profile xbox_wrapped_profiler_difference(Xbox_wrapped_Profile current, Xbox_wrapped_Profile previous);
Xbox_wrapped_Interval xbox_wrapped_profile_interval(uint32_t work_ms, uint32_t gp0_tenths,
                                      Xbox_wrapped_Profile delta);
#endif
