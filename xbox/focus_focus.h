#ifndef OPENSPYROX_XBOX_FOCUS_FOCUS_H
#define OPENSPYROX_XBOX_FOCUS_FOCUS_H
#include <stdint.h>
#include "preview_preview.h"
/* Read-only diagnostic viewport over Xbox_vram PS1 VRAM. No frame allocation. */
typedef struct Xbox_focus_View {
    uint32_t x, y, width, height;
} Xbox_focus_View;
Xbox_focus_View xbox_focus_view(uint32_t full_w, uint32_t full_h,
                       uint32_t zoom, uint32_t center_x, uint32_t center_y);
void xbox_focus_pan(uint32_t full_w, uint32_t full_h, uint32_t zoom,
                uint32_t *center_x, uint32_t *center_y, int dx, int dy);
uint32_t xbox_focus_average(Xbox_preview_ReadWord readword, void *opaque,
                        uint32_t display_x, uint32_t display_y,
                        uint32_t full_w, uint32_t full_h, uint32_t is_24bpp,
                        Xbox_focus_View view, uint32_t col, uint32_t row);
#endif
