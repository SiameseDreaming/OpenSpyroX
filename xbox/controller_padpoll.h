#ifndef OPENSPYROX_XBOX_CONTROLLER_PADPOLL_H
#define OPENSPYROX_XBOX_CONTROLLER_PADPOLL_H
#include <stdint.h>

/* Guest pad import is STILL telemetry-only. No invented PS1 pad state. */
#define XBOX_controller_PER_VBLANK_MAX 32u
#define XBOX_controller_LIFETIME_MAX 32768u

/* Return 1 only for a bounded poll. Guest VBlank comes from the existing
 * cooperative Psyz_VideoVSync bridge; never inferred from host UI frames. */
uint32_t xbox_controller_padpoll_step(uint32_t init_seen, uint32_t host_connected,
                            uint32_t host_buttons, uint32_t guest_vblank);
uint32_t xbox_controller_padpoll_tick(void);
uint32_t xbox_controller_padpoll_batch(void);
uint32_t xbox_controller_padpoll_peak(void);
uint32_t xbox_controller_padpoll_total(void);
/* guard: 0=none, 1=excess polls per VBlank, 2=no init,
 *        3=total budget, 4=guest VBlank count went backwards. */
uint32_t xbox_controller_padpoll_guard(void);
#endif
