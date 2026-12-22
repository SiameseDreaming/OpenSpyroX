/* Xbox_write: a small, bounded CPU pixel writer into Xbox_vram's EXISTING VRAM.
 * This file MUST be text-included immediately after xbox_vram_vram.c in the
 * same import translation unit; vram14_pixels is deliberately file-static.
 * No second VRAM allocation, PS1 RAM alias or image-transfer modifications.
 */
#include "write_gpu.h"
uint16_t xbox_write_vram_plot_rgb(int32_t x,int32_t y,uint32_t rgb) {
    uint16_t c;
    if (x<0 || y<0 || x>=(int32_t)XBOX_vram_VRAM_WIDTH ||
        y>=(int32_t)XBOX_vram_VRAM_HEIGHT) return 0u;
    /* PS1 15-bit VRAM: red bits 0-4, green 5-9, blue 10-14.
     * The GP0 0x30 path is opaque; other packet/mask modes fail closed. */
    c=(uint16_t)((((rgb>>16)&255u)>>3) |
                 (((((rgb>>8)&255u)>>3)&31u)<<5) |
                 (((((rgb)&255u)>>3)&31u)<<10));
    vram14_pixels[(uint32_t)y*XBOX_vram_VRAM_WIDTH+(uint32_t)x]=c;
    return c;
}
