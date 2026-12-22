#include "native_prim.h"
#include <string.h>
SpyroMemory *x_live_prim_owner;
uint8_t *x_live_prim_buffer;
volatile uint32_t x_live_prim_requests, x_live_prim_first, x_live_prim_last;

void xbox_primitive_prim_attach(SpyroMemory *owner, uint8_t *buffer, uint32_t size) {
    x_live_prim_owner = 0;
    x_live_prim_buffer = 0;
    x_live_prim_requests = x_live_prim_first = x_live_prim_last = 0;
    if (!owner || !buffer || size != XBOX_primitive_PRIM_BYTES) return;
    memset(buffer, 0, XBOX_primitive_PRIM_BYTES);
    x_live_prim_owner = owner;
    x_live_prim_buffer = buffer;
}
void *xbox_primitive_prim_translate(SpyroMemory *owner, uint32_t guest, uint32_t length) {return x_live_translate(owner,guest,length);}
uint32_t xbox_primitive_prim_ready(void) { return x_live_prim_buffer && x_live_prim_owner; }
uint32_t xbox_primitive_prim_requests(void) { return x_live_prim_requests; }
uint32_t xbox_primitive_prim_first(void) { return x_live_prim_first; }
uint32_t xbox_primitive_prim_last(void) { return x_live_prim_last; }

#include "platform_guest_memory.c"
