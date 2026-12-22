#ifndef OPENSPYROX_XBOX_INPUT_PADPOLL_H
#define OPENSPYROX_XBOX_INPUT_PADPOLL_H
#include <stdint.h>

/* Safety limit for the diagnostic-only bridge; NOT a game frame limit. */
#define XBOX_input_MAX_POLL_CALLS 256u

/*
 * Upstream Psyz_PadsPoll is `void Psyz_PadsPoll(void)`; the wasm import is
 * w2c_env_Psyz_PadsPoll(struct w2c_env *). It has NO guest pointer arguments.
 *
 * This bridge does not translate the Xbox pad into PS1 guest memory. The
 * host snapshot is telemetry copied from the existing Xbox_pad main loop and
 * may be stale while a guest call is executing.
 */
void xbox_input_padpoll_reset(void);
uint32_t xbox_input_padpoll_step(uint32_t init_seen,
                            uint32_t host_connected, uint32_t host_buttons);
uint32_t xbox_input_padpoll_calls(void);
uint32_t xbox_input_padpoll_guard_reason(void);
uint32_t xbox_input_padpoll_init_seen(void);
uint32_t xbox_input_padpoll_host_connected(void);
uint32_t xbox_input_padpoll_host_buttons(void);
#endif
