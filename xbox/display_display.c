/* Open-Spyro Xbox_display: PS1 display-register state bridge.
 * Source ABI: open-spyro src/native/host/imports.c (Draw_Display* and Draw_SetDisplayMode)
 * Mode bitfields: PsyZ psyz/src/draw.h DisplayMode (32-bit little-endian).
 * This records state ONLY. It does not drive Xbox video hardware, show PS1 VRAM,
 * render GPU primitives, or claim to implement GPU synchronisation.
 */
#include "display_display.h"
#include <stdint.h>
#ifndef XBOX_display_HOST_TEST
#include "memory_memory_adapter.h"
#else
struct w2c_env { int unused; };
extern uint8_t *xbox_memory_guest_checked(uint64_t addr, uint64_t len);
#endif

struct w2c_env;
static uint32_t disp16_resets, disp16_enables, disp16_on, disp16_bad_enable;
static uint32_t disp16_areas, disp16_x, disp16_y;
static uint32_t disp16_h_ranges, disp16_hstart, disp16_hend;
static uint32_t disp16_v_ranges, disp16_vstart, disp16_vend;
static uint32_t disp16_modes, disp16_raw, disp16_bad_bits;

void xbox_display_display_reset(void) {
    disp16_resets=disp16_enables=disp16_on=disp16_bad_enable=0;
    disp16_areas=disp16_x=disp16_y=0;
    disp16_h_ranges=disp16_hstart=disp16_hend=0;
    disp16_v_ranges=disp16_vstart=disp16_vend=0;
    disp16_modes=disp16_raw=disp16_bad_bits=0;
}
uint32_t xbox_display_reset_calls(void) { return disp16_resets; }
uint32_t xbox_display_enable_calls(void) { return disp16_enables; }
uint32_t xbox_display_display_on(void) { return disp16_on; }
uint32_t xbox_display_bad_enable(void) { return disp16_bad_enable; }
uint32_t xbox_display_area_calls(void) { return disp16_areas; }
uint32_t xbox_display_area_x(void) { return disp16_x; }
uint32_t xbox_display_area_y(void) { return disp16_y; }
uint32_t xbox_display_h_range_calls(void) { return disp16_h_ranges; }
uint32_t xbox_display_h_start(void) { return disp16_hstart; }
uint32_t xbox_display_h_end(void) { return disp16_hend; }
uint32_t xbox_display_v_range_calls(void) { return disp16_v_ranges; }
uint32_t xbox_display_v_start(void) { return disp16_vstart; }
uint32_t xbox_display_v_end(void) { return disp16_vend; }
uint32_t xbox_display_mode_calls(void) { return disp16_modes; }
uint32_t xbox_display_mode_raw(void) { return disp16_raw; }
uint32_t xbox_display_mode_width(void) {
    if (disp16_raw & 0x40u) return 384u;
    switch (disp16_raw & 3u) { case 0: return 256; case 1: return 320;
                                    case 2: return 512; default: return 640; }
}
uint32_t xbox_display_mode_height(void) { return (disp16_raw & 4u) ? 480u : 240u; }
uint32_t xbox_display_mode_pal(void) { return (disp16_raw >> 3) & 1u; }
uint32_t xbox_display_mode_rgb24(void) { return (disp16_raw >> 4) & 1u; }
uint32_t xbox_display_mode_interlace(void) { return (disp16_raw >> 5) & 1u; }
uint32_t xbox_display_invalid_mode_bits(void) { return disp16_bad_bits; }

void w2c_env_Draw_Reset(struct w2c_env *env) {
    (void)env;
    /* Reset PS1 GPU display configuration; preserve already loaded CPU VRAM
       and independent diagnostic counters. Do not reset the Xbox renderer. */
    disp16_on=0;
    disp16_x=disp16_y=0;
    disp16_hstart=disp16_hend=disp16_vstart=disp16_vend=0;
    disp16_raw=0;
    ++disp16_resets;
}
void w2c_env_Draw_DisplayEnable(struct w2c_env *env, uint32_t on) {
    (void)env;
    if (on>1u) ++disp16_bad_enable;
    disp16_on=on;
    ++disp16_enables;
}
void w2c_env_Draw_DisplayArea(struct w2c_env *env, uint32_t x, uint32_t y) {
    (void)env;
    /* Keep the requested raw VRAM origin. Hardware masking/presentation will
       be implemented at the GPU-display boundary, not silently here. */
    disp16_x=x; disp16_y=y;
    ++disp16_areas;
}
void w2c_env_Draw_DisplayHorizontalRange(struct w2c_env *env, uint32_t a, uint32_t b) {
    (void)env;
    disp16_hstart=a; disp16_hend=b;
    ++disp16_h_ranges;
}
void w2c_env_Draw_DisplayVerticalRange(struct w2c_env *env, uint32_t a, uint32_t b) {
    (void)env;
    disp16_vstart=a; disp16_vend=b;
    ++disp16_v_ranges;
}
void w2c_env_Draw_SetDisplayMode(struct w2c_env *env, uint32_t guest_mode) {
    const uint8_t *p;
    uint32_t raw;
    (void)env;
    /* The wasm32 guest's DisplayMode uses 32-bit little-endian bitfields.
       Read via the same bounded address translator as the real game code. */
    p=xbox_memory_guest_checked(guest_mode, 4u);
    raw=(uint32_t)p[0] | ((uint32_t)p[1]<<8) |
        ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
    if (raw & ~0xffu) ++disp16_bad_bits;
    disp16_raw=raw;
    ++disp16_modes;
}
