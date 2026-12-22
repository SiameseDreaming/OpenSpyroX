#ifndef OPENSPYROX_XBOX_DISPLAY_DISPLAY_H
#define OPENSPYROX_XBOX_DISPLAY_DISPLAY_H
#include <stdint.h>
/* PlayStation display-register state, NOT an Xbox video-mode switch or renderer. */
void xbox_display_display_reset(void);
uint32_t xbox_display_reset_calls(void);
uint32_t xbox_display_enable_calls(void);
uint32_t xbox_display_display_on(void);
uint32_t xbox_display_bad_enable(void);
uint32_t xbox_display_area_calls(void);
uint32_t xbox_display_area_x(void);
uint32_t xbox_display_area_y(void);
uint32_t xbox_display_h_range_calls(void);
uint32_t xbox_display_h_start(void);
uint32_t xbox_display_h_end(void);
uint32_t xbox_display_v_range_calls(void);
uint32_t xbox_display_v_start(void);
uint32_t xbox_display_v_end(void);
uint32_t xbox_display_mode_calls(void);
uint32_t xbox_display_mode_raw(void);
uint32_t xbox_display_mode_width(void);
uint32_t xbox_display_mode_height(void);
uint32_t xbox_display_mode_pal(void);
uint32_t xbox_display_mode_rgb24(void);
uint32_t xbox_display_mode_interlace(void);
uint32_t xbox_display_invalid_mode_bits(void);
#endif
