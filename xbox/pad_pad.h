#ifndef OPENSPYROX_XBOX_PAD_PAD_H
#define OPENSPYROX_XBOX_PAD_PAD_H
#include <stdint.h>

/* Xbox_pad: MyPadInit ABI bridge and SDL controller instrumentation.
 * The 32-bit argument is the *mode* (see upstream native/host/imports.c).
 * No guest controller state is synthesised, and Psyz_PadsPoll still traps.
 */
void xbox_pad_pad_reset(void);
void xbox_pad_pad_snapshot(uint32_t connected, uint32_t sdl_button_mask);
uint32_t xbox_pad_pad_init_calls(void);
uint32_t xbox_pad_pad_init_mode_raw(void);
uint32_t xbox_pad_pad_seen_init(void);
uint32_t xbox_pad_pad_connected(void);
uint32_t xbox_pad_pad_sdl_buttons(void);
uint32_t xbox_pad_pad_samples(void);

struct w2c_env;
void w2c_env_MyPadInit(struct w2c_env *env, uint32_t mode);
#endif
