#pragma once
#include "primitive_prim.h"
extern SpyroMemory *x_live_prim_owner;
extern uint8_t *x_live_prim_buffer;
extern volatile uint32_t x_live_prim_requests, x_live_prim_first, x_live_prim_last;
static inline __attribute__((always_inline)) void *x_live_translate(SpyroMemory *owner, uint32_t guest, uint32_t length) {
    uint32_t offset;
    if (!x_live_prim_buffer || owner != x_live_prim_owner || !owner) return 0;
    if (guest < XBOX_primitive_PRIM_BASE || guest >= XBOX_primitive_PRIM_END) return 0;
    offset = guest - XBOX_primitive_PRIM_BASE;
    if (length > XBOX_primitive_PRIM_BYTES - offset) return 0;
#ifndef X_live_LEAN
    if (x_live_prim_requests == 0) x_live_prim_first = guest;
    ++x_live_prim_requests;
    x_live_prim_last = guest;
#endif
    return x_live_prim_buffer + offset;
}
