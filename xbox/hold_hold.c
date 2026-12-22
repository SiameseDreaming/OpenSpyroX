#include "hold_hold.h"
#include <stddef.h>

void xbox_hold_hold_reset(Xbox_hold_Hold *hold) {
    if (!hold) return;
    /* No need to clear 1.17 MiB; valid=0 means its contents are never shown. */
    hold->valid=hold->captures=hold->replays=hold->rejected=0u;
    hold->last_hash=hold->last_yield=0u;
}

int xbox_hold_hold_capture(Xbox_hold_Hold *hold, Xbox_preview_ReadWord read_word,
    void *context, uint32_t dx, uint32_t dy, uint32_t width,
    uint32_t height, uint32_t rgb24, uint32_t yield_count) {
    Xbox_step_PresentStats s;
    if (!hold) return 0;
    /* The presenter validates source ranges BEFORE writing the cached buffer.
       Therefore a failed capture leaves the previous frame intact. */
    if (!xbox_step_present_frame(read_word,context,dx,dy,width,height,rgb24,
            hold->pixels,XBOX_hold_HOLD_W*4u,
            XBOX_hold_HOLD_W,XBOX_hold_HOLD_H,0u,&s)) {
        ++hold->rejected;
        return 0;
    }
    hold->valid=1u;
    ++hold->captures;
    hold->last_yield=yield_count;
    hold->last_hash=s.fnv1a;
    return 1;
}

int xbox_hold_hold_blit(Xbox_hold_Hold *hold, uint32_t *dest,
    uint32_t pitch_bytes, uint32_t width, uint32_t height) {
    uint32_t y;
    if (!hold || !hold->valid || !dest ||
        width!=XBOX_hold_HOLD_W || height!=XBOX_hold_HOLD_H ||
        (pitch_bytes & 3u) || pitch_bytes<XBOX_hold_HOLD_W*4u ||
        pitch_bytes>16384u) {
        if (hold) ++hold->rejected;
        return 0;
    }
    for(y=0u;y<XBOX_hold_HOLD_H;++y)
        __builtin_memcpy((uint8_t*)dest + (size_t)y*pitch_bytes,
               hold->pixels + (size_t)y*XBOX_hold_HOLD_W,
               XBOX_hold_HOLD_W*4u);
    ++hold->replays;
    return 1;
}
