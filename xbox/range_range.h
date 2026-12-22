#ifndef XBOX_range_RANGE_H
#define XBOX_range_RANGE_H
#include "psx_memory_xbox.h"

/* UI writes while parked. Both paths retain the real checked pointer lookup. */
void xbox_range_range_set(uint32_t enabled);

#ifdef XBOX_range_ADAPTER
static volatile uint32_t x_range_range;
void xbox_range_range_set(uint32_t enabled) { x_range_range = enabled != 0; }

/* Called only after both uint64_t arguments fit in uint32_t, with attached
 * memory. Mirror platform_guest_memory.c's start windows and actual capacities.
 * Subtraction after the offset check prevents wrap. No host pointer is kept. */
static inline int x_range_fits(const uint8_t *base, uint32_t offset,
                           uint32_t length, uint32_t capacity) {
    return base && offset <= capacity && length <= capacity - offset;
}

static inline int x_range_valid(SpyroMemory *m, uint32_t a, uint32_t n) {
    uint32_t offset = a - 0x80000000u;
    if (offset < SPYRO_RAM_SIZE)
        return x_range_fits(m->ram, offset, n, SPYRO_RAM_SIZE);
    if (a < SPYRO_RAM_SIZE)
        return x_range_fits(m->ram, a, n, SPYRO_RAM_SIZE);
    offset = a - 0xa0000000u;
    if (offset < SPYRO_RAM_SIZE)
        return x_range_fits(m->ram, offset, n, SPYRO_RAM_SIZE);
    offset = a - SPYRO_MODULE_BASE;
    if (offset < SPYRO_MODULE_LIMIT)
        return x_range_fits(m->module, offset, n, m->module_size);
    offset = a - SPYRO_STACK_BASE;
    if (offset < SPYRO_STACK_LIMIT)
        return x_range_fits(m->stack, offset, n, m->stack_size);
    /* Scratch, primitive ownership/counters and unmapped ranges stay canonical.
     * The adapter handles exact GP1 accesses before this point. */
    return spyro_guest_ptr(m, a, n) != NULL;
}
#endif
#endif
