#include "psx_memory_xbox.h"
#include "../primitive_prim.h"
#include <string.h>

void spyro_memory_init(SpyroMemory *m, uint8_t *ram, uint8_t *scratch) {
    memset(m, 0, sizeof(*m));
    m->ram = ram;
    m->scratch = scratch;
    memset(ram, 0, SPYRO_RAM_SIZE);
    memset(scratch, 0, SPYRO_SCRATCH_SIZE);
}
void spyro_memory_set_wasm(SpyroMemory *m,
                           uint8_t *module, uint32_t module_size,
                           uint8_t *stack, uint32_t stack_size) {
    /* Bad sizes disable the optional region rather than overflowing it. */
    m->module = module_size <= SPYRO_MODULE_LIMIT ? module : NULL;
    m->module_size = m->module ? module_size : 0;
    m->stack = stack_size <= SPYRO_STACK_LIMIT ? stack : NULL;
    m->stack_size = m->stack ? stack_size : 0;
}
static void *checked(uint8_t *p, uint32_t offset,
                     uint32_t length, uint32_t capacity) {
    if (!p || offset > capacity || length > capacity - offset) return NULL;
    return p + offset;
}
void *spyro_guest_ptr(SpyroMemory *m, uint32_t addr, uint32_t length) {
    /* Zero page, KSEG0 and KSEG1 are the SAME retail RAM bytes.
       We deliberately do not map the 6 MiB devkit-only extension. */
    if (addr < SPYRO_RAM_SIZE)
        return checked(m->ram, addr, length, SPYRO_RAM_SIZE);
    /* Xbox_primitive: two native __psyz 512-KiB primitive buffers, NOT RAM mirrors. */
    if (addr >= XBOX_primitive_PRIM_BASE && addr < XBOX_primitive_PRIM_END)
        return xbox_primitive_prim_translate(m, addr, length);
    if (addr >= 0x80000000u && addr < 0x80200000u)
        return checked(m->ram, addr - 0x80000000u, length, SPYRO_RAM_SIZE);
    if (addr >= 0xa0000000u && addr < 0xa0200000u)
        return checked(m->ram, addr - 0xa0000000u, length, SPYRO_RAM_SIZE);
    if (addr >= 0x1f800000u && addr < 0x1f800400u)
        return checked(m->scratch, addr - 0x1f800000u, length, SPYRO_SCRATCH_SIZE);
    if (addr >= SPYRO_MODULE_BASE && addr < SPYRO_MODULE_BASE + SPYRO_MODULE_LIMIT)
        return checked(m->module, addr - SPYRO_MODULE_BASE, length, m->module_size);
    if (addr >= SPYRO_STACK_BASE && addr < SPYRO_STACK_BASE + SPYRO_STACK_LIMIT)
        return checked(m->stack, addr - SPYRO_STACK_BASE, length, m->stack_size);
    return NULL;
}
