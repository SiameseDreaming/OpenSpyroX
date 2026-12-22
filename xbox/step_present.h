#ifndef XBOX_step_PRESENT_H
#define XBOX_step_PRESENT_H
#include <stdint.h>
#include "preview_preview.h"

/* CPU pixel copy into the pbkit-managed A8R8G8B8 scanout surface.
   The Xbox NV2A owns the display/flip. This is NOT PS1 primitive rendering. */
#define XBOX_step_MAX_OUTPUT_W 640u
#define XBOX_step_MAX_OUTPUT_H 480u

typedef struct Xbox_step_PresentStats {
    uint32_t source_width, source_height;
    uint32_t output_width, output_height;
    uint32_t image_x, image_y, image_width, image_height;
    uint32_t nonblack_source_pixels;
    uint32_t fnv1a;
    uint32_t reason; /* 0 OK, 1 invalid source, 2 invalid destination */
} Xbox_step_PresentStats;

/* mode 0 = fill output, mode 1 = centre native 1:1 pixels.
   output_pitch_bytes is the actual (possibly padded) pbkit backbuffer pitch.
   output buffer must contain at least output_height * output_pitch_bytes. */
int xbox_step_present_frame(Xbox_preview_ReadWord read_word, void *read_context,
                         uint32_t source_x, uint32_t source_y,
                         uint32_t source_width, uint32_t source_height,
                         uint32_t rgb24,
                         uint32_t *output, uint32_t output_pitch_bytes,
                         uint32_t output_width, uint32_t output_height,
                         uint32_t mode, Xbox_step_PresentStats *stats);
#endif
