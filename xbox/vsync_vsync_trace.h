#ifndef XBOX_vsync_VSYNC_TRACE_H
#define XBOX_vsync_VSYNC_TRACE_H
#include <stdint.h>
#define XBOX_vsync_SITES 6u
#define XBOX_vsync_BINS 5u
/* Only records the native caller return PC and timing import arguments.
   Does not read guest RAM, change validation, advance frames or modify input. */
void xbox_vsync_vsync_reset(void);
void xbox_vsync_vsync_record(uint32_t caller_pc, uint32_t mode,
                         uint32_t before_tick, uint32_t after_tick,
                         uint32_t guard_reason);
uint32_t xbox_vsync_calls(void);
uint32_t xbox_vsync_queries(void);
uint32_t xbox_vsync_wait_modes(void);
uint32_t xbox_vsync_first_pc(void);
uint32_t xbox_vsync_last_pc(void);
uint32_t xbox_vsync_first_tick(void);
uint32_t xbox_vsync_last_tick(void);
uint32_t xbox_vsync_last_mode(void);
uint32_t xbox_vsync_guard_pc(void);
uint32_t xbox_vsync_guard_reason(void);
uint32_t xbox_vsync_site_count(void);
uint32_t xbox_vsync_site_pc(uint32_t index);
uint32_t xbox_vsync_site_hits(uint32_t index);
uint32_t xbox_vsync_overflow(void);
uint32_t xbox_vsync_bin(uint32_t index);
#endif
