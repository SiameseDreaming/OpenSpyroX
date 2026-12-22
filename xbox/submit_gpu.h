#ifndef OPENSPYROX_XBOX_SUBMIT_GPU_H
#define OPENSPYROX_XBOX_SUBMIT_GPU_H
#include <stdint.h>
/* GP0(2Ah) semi-transparent flat quad, 5 words into shared Xbox_vram PS1 VRAM. */
void xbox_submit_draw_mode_word(uint32_t gp0_word);
uint16_t xbox_submit_blend_rgb555(uint16_t bg,uint16_t fg,uint32_t abr);
uint32_t xbox_submit_quad_count(void);
uint32_t xbox_submit_quad_pixels(void);
uint32_t xbox_submit_quad_duplicates(void);
uint32_t xbox_submit_quad_clipped(void);
uint32_t xbox_submit_quad_degenerate(void);
uint32_t xbox_submit_last_colour(void);
uint32_t xbox_submit_last_xy(uint32_t i);
uint32_t xbox_submit_blend_known(void);
uint32_t xbox_submit_blend_mode(void);
uint32_t xbox_submit_blend_source(void);
uint32_t xbox_submit_last_bg(void);
uint32_t xbox_submit_last_fg(void);
uint32_t xbox_submit_last_out(void);
#endif
