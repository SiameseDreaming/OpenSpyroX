#ifndef OPENSPYROX_XBOX_SYNC_VSYNC_H
#define OPENSPYROX_XBOX_SYNC_VSYNC_H
#include <stdint.h>

/* Diagnostic timing bridge: not PS1 GPU presentation or precise timing. */
#define XBOX_sync_MAX_WAITED_VBLANKS 120u
#define XBOX_sync_MAX_WAIT_PER_CALL 4u
#define XBOX_sync_MAX_TOTAL_CALLS 10000u

/* Hooked to native Xbox functions in game/main.c; injected in host tests. */
void xbox_sync_vsync_set_hooks(uint32_t (*now_ms)(void), void (*wait_vblank)(void));
void xbox_sync_vsync_reset(void);
uint32_t xbox_sync_vsync_step(uint32_t mode);
uint32_t xbox_sync_vsync_calls(void);
uint32_t xbox_sync_vsync_query_calls(void);
uint32_t xbox_sync_vsync_wait_calls(void);
uint32_t xbox_sync_vsync_waited_vblanks(void);
uint32_t xbox_sync_vsync_last_mode(void);
uint32_t xbox_sync_vsync_last_return(void);
uint32_t xbox_sync_vsync_guard_reason(void);

#endif
