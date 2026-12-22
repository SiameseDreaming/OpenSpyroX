/* Open-Spyro Xbox_pad: conservative MyPadInit import implementation.
 * Source: open-spyro src/native/host/imports.c lines 171-174:
 *     void w2c_env_MyPadInit(struct w2c_env *e, u32 mode) { MyPadInit((int)mode); }
 * This function takes a value, NOT a pointer to PS1 gamepad memory.
 * It records the request and returns so startup can encounter the next
 * unimplemented import. It DOES NOT claim to initialise the PS1 pad layer.
 */
#include "pad_pad.h"

static uint32_t pad17_calls, pad17_mode, pad17_seen;
static uint32_t pad17_connected, pad17_buttons, pad17_samples;

void xbox_pad_pad_reset(void) {
    pad17_calls = pad17_mode = pad17_seen = 0;
    pad17_connected = pad17_buttons = pad17_samples = 0;
}

void xbox_pad_pad_snapshot(uint32_t connected, uint32_t sdl_button_mask) {
    pad17_connected = connected ? 1u : 0u;
    pad17_buttons = pad17_connected ? sdl_button_mask : 0u;
    ++pad17_samples;
}

void w2c_env_MyPadInit(struct w2c_env *env, uint32_t mode) {
    (void)env;
    ++pad17_calls;
    pad17_mode = mode;
    pad17_seen = 1;
    /* Only this import is released. Real guest pad polling is not yet wired;
       Psyz_PadsPoll remains an intentional trap in xbox_pad_imports.c. */
}

uint32_t xbox_pad_pad_init_calls(void) { return pad17_calls; }
uint32_t xbox_pad_pad_init_mode_raw(void) { return pad17_mode; }
uint32_t xbox_pad_pad_seen_init(void) { return pad17_seen; }
uint32_t xbox_pad_pad_connected(void) { return pad17_connected; }
uint32_t xbox_pad_pad_sdl_buttons(void) { return pad17_buttons; }
uint32_t xbox_pad_pad_samples(void) { return pad17_samples; }
