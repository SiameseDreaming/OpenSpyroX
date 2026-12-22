#include "step_present.h"
#include <stddef.h>

/* This is deliberately static and bounded: no second 512x240 framebuffer.
   A single decoded row is reused for every destination scanline. */
static uint32_t xbox_step_decoded_row[XBOX_step_MAX_OUTPUT_W];

int xbox_step_present_frame(Xbox_preview_ReadWord read_word, void *read_context,
                         uint32_t source_x, uint32_t source_y,
                         uint32_t source_width, uint32_t source_height,
                         uint32_t rgb24,
                         uint32_t *output, uint32_t output_pitch_bytes,
                         uint32_t output_width, uint32_t output_height,
                         uint32_t mode, Xbox_step_PresentStats *stats) {
    Xbox_step_PresentStats s = {0};
    uint32_t x, y, view_w, view_h, start_x, start_y, old_src_y = UINT32_MAX;
    uint32_t stride;
    if (!stats) return 0;
    s.source_width=source_width; s.source_height=source_height;
    s.output_width=output_width; s.output_height=output_height;
    s.fnv1a=2166136261u;
    *stats=s;
    if (!read_word || !source_width || !source_height ||
        source_width > 640u || source_height > 512u ||
        source_x >= 1024u || source_y >= 512u ||
        source_height > 512u-source_y ||
        (rgb24 ? (source_x*2u+source_width*3u > 2048u)
               : (source_width > 1024u-source_x))) {
        stats->reason=1u;
        return 0;
    }
    if (!output || !output_width || !output_height ||
        output_width > XBOX_step_MAX_OUTPUT_W || output_height > XBOX_step_MAX_OUTPUT_H ||
        output_pitch_bytes % 4u || output_pitch_bytes < output_width*4u ||
        output_pitch_bytes > 16384u || mode > 1u) {
        stats->reason=2u;
        return 0;
    }
    stride=output_pitch_bytes/4u;
    view_w=output_width; view_h=output_height;
    if (mode==1u) {
        view_w=(source_width < output_width) ? source_width : output_width;
        view_h=(source_height < output_height) ? source_height : output_height;
    }
    start_x=(output_width-view_w)/2u;
    start_y=(output_height-view_h)/2u;
    s.image_x=start_x; s.image_y=start_y;
    s.image_width=view_w; s.image_height=view_h;
    for (y=0; y<output_height; ++y) {
        uint32_t *target=output + (size_t)y * stride;
        if (y < start_y || y >= start_y+view_h) {
            for (x=0; x<output_width; ++x) target[x]=0xFF000000u;
            continue;
        }
        {
            uint32_t sy=((y-start_y)*source_height)/view_h;
            if (sy >= source_height) sy=source_height-1u;
            if (sy!=old_src_y) {
                for (x=0; x<view_w; ++x) {
                    uint32_t sx=(x*source_width)/view_w;
                    uint32_t c;
                    if (sx >= source_width) sx=source_width-1u;
                    c=xbox_preview_preview_rgb(read_word,read_context,
                                         source_x,source_y,source_width,source_height,
                                         rgb24,sx,sy);
                    xbox_step_decoded_row[x]=0xFF000000u | c;
                    if (c) ++s.nonblack_source_pixels;
                    s.fnv1a=(s.fnv1a^c)*16777619u;
                }
                old_src_y=sy;
            }
        }
        for (x=0; x<start_x; ++x) target[x]=0xFF000000u;
        for (x=0; x<view_w; ++x) target[start_x+x]=xbox_step_decoded_row[x];
        for (x=start_x+view_w; x<output_width; ++x) target[x]=0xFF000000u;
    }
    *stats=s;
    return 1;
}
