/* Xbox_focus: fixed-memory, read-only PS1 VRAM zoom / 3x3 box sampler.
 * Samples decoded RGB pixels via the existing validated Xbox_preview reader.
 * Produces ONLY an Xbox PBKit diagnostic snapshot; not live game video. */
#include "focus_focus.h"

Xbox_focus_View xbox_focus_view(uint32_t fw, uint32_t fh, uint32_t zoom,
                       uint32_t cx, uint32_t cy) {
    Xbox_focus_View out = {0u, 0u, 0u, 0u};
    if (!fw || !fh || fw > 640u || fh > 512u || zoom > 2u) return out;
    out.width = fw >> zoom;
    out.height = fh >> zoom;
    if (!out.width) out.width = 1u;
    if (!out.height) out.height = 1u;
    if (cx > fw) cx = fw;
    if (cy > fh) cy = fh;
    out.x = cx > out.width / 2u ? cx - out.width / 2u : 0u;
    out.y = cy > out.height / 2u ? cy - out.height / 2u : 0u;
    if (out.x > fw - out.width) out.x = fw - out.width;
    if (out.y > fh - out.height) out.y = fh - out.height;
    return out;
}

void xbox_focus_pan(uint32_t fw, uint32_t fh, uint32_t zoom,
                uint32_t *cx, uint32_t *cy, int dx, int dy) {
    Xbox_focus_View v;
    int64_t x, y, step_x, step_y;
    if (!cx || !cy) return;
    v = xbox_focus_view(fw, fh, zoom, *cx, *cy);
    if (!v.width || !v.height) return;
    step_x = v.width / 3u;
    step_y = v.height / 3u;
    if (!step_x) step_x = 1;
    if (!step_y) step_y = 1;
    x = (int64_t)*cx + (int64_t)dx * step_x;
    y = (int64_t)*cy + (int64_t)dy * step_y;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x > fw) x = fw;
    if (y > fh) y = fh;
    *cx = (uint32_t)x;
    *cy = (uint32_t)y;
}

uint32_t xbox_focus_average(Xbox_preview_ReadWord readword, void *ctx,
                        uint32_t dx, uint32_t dy,
                        uint32_t fw, uint32_t fh, uint32_t rgb24,
                        Xbox_focus_View v, uint32_t col, uint32_t row) {
    uint32_t rr=0, gg=0, bb=0, sx, sy;
    if (!readword || !fw || !fh || col >= XBOX_preview_PREVIEW_COLS ||
        row >= XBOX_preview_PREVIEW_ROWS || !v.width || !v.height ||
        v.x >= fw || v.y >= fh || v.width > fw - v.x ||
        v.height > fh - v.y) return 0u;
    /* Three samples each direction: unlike one centre pixel, this tends
       to retain thin text strokes even in the full-frame downsample. */
    for (sy=0; sy<3u; ++sy) for (sx=0; sx<3u; ++sx) {
        uint32_t x = v.x + (((col*3u + sx)*2u + 1u)*v.width) /
                            (XBOX_preview_PREVIEW_COLS * 6u);
        uint32_t y = v.y + (((row*3u + sy)*2u + 1u)*v.height) /
                            (XBOX_preview_PREVIEW_ROWS * 6u);
        uint32_t c;
        if (x >= v.x + v.width) x = v.x + v.width - 1u;
        if (y >= v.y + v.height) y = v.y + v.height - 1u;
        c = xbox_preview_preview_rgb(readword, ctx, dx, dy, fw, fh, rgb24, x, y);
        rr += (c >> 16) & 255u;
        gg += (c >> 8) & 255u;
        bb += c & 255u;
    }
    return ((rr/9u) << 16) | ((gg/9u) << 8) | (bb/9u);
}
