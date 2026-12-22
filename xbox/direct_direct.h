#ifndef XBOX_direct_DIRECT_H
#define XBOX_direct_DIRECT_H
#include "math_scalar.h"
#include "psx_memory_xbox.h"

/* The adapter publishes its attached memory only at a parked handoff.
 * Counters have one writer (guest) and are read/reset only while parked. */
extern SpyroMemory *volatile x_direct_memory;
extern uint32_t x_direct_ram_hits, x_direct_module_hits;
void xbox_direct_direct_set(uint32_t enabled);

/* Inline inside the typed wasm2c load/store bodies. Keep the fallback for
 * anything we cannot prove is wholly contained in a currently backed region. */
static inline __attribute__((always_inline))
uint8_t *xbox_direct_scalar_checked(uint64_t address, uint64_t length) {
    SpyroMemory *m = x_direct_memory;
    if (m && address <= UINT32_MAX && length <= UINT32_MAX) {
        uint32_t a = (uint32_t)address, n = (uint32_t)length;
        uint32_t offset = a - SPYRO_MODULE_BASE;
        if (offset < SPYRO_MODULE_LIMIT && m->module &&
            offset <= m->module_size && n <= m->module_size - offset) {
            ++x_direct_module_hits;
            return m->module + offset;
        }
        if (a < SPYRO_RAM_SIZE)
            offset = a;
        else if (a - 0x80000000u < SPYRO_RAM_SIZE)
            offset = a - 0x80000000u;
        else
            offset = a - 0xa0000000u;
        if (offset < SPYRO_RAM_SIZE && n <= SPYRO_RAM_SIZE - offset && m->ram) {
            ++x_direct_ram_hits;
            return m->ram + offset;
        }
    }
    return xbox_math_scalar_checked(address, length);
}
#endif
