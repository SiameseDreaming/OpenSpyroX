#ifndef OPENSPYROX_XBOX_HOLD_HOLD_H
#define OPENSPYROX_XBOX_HOLD_HOLD_H
#include <stdint.h>
#include "step_present.h"
/* One Xbox-side A8R8G8B8 scanout snapshot, never PS1 guest memory/VRAM.
   This is ~1.17 MiB of the console's existing stock 64 MiB RAM. */
#define XBOX_hold_HOLD_W 640u
#define XBOX_hold_HOLD_H 480u
#define XBOX_hold_HOLD_BYTES (XBOX_hold_HOLD_W * XBOX_hold_HOLD_H * 4u)
typedef struct Xbox_hold_Hold {
    uint32_t pixels[XBOX_hold_HOLD_W * XBOX_hold_HOLD_H];
    uint32_t valid, captures, replays, rejected, last_hash, last_yield;
} Xbox_hold_Hold;
void xbox_hold_hold_reset(Xbox_hold_Hold *hold);
/* Call ONLY with the cooperative guest parked at a VSync yield.
   On invalid arguments, preserve any previously captured frame. */
int xbox_hold_hold_capture(Xbox_hold_Hold *hold, Xbox_preview_ReadWord read_word,
    void *context, uint32_t dx, uint32_t dy, uint32_t width,
    uint32_t height, uint32_t rgb24, uint32_t yield_count);
/* Safe while the guest runs: reads only Xbox-side cached pixels.
   Caller must wait for pbkit/NV2A to release the destination surface. */
int xbox_hold_hold_blit(Xbox_hold_Hold *hold, uint32_t *dest,
    uint32_t pitch_bytes, uint32_t width, uint32_t height);
#endif
