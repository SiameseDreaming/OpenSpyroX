#ifndef SPYRO_XBOX_PSX_MEMORY_H
#define SPYRO_XBOX_PSX_MEMORY_H
#include <stdint.h>
#include <stddef.h>

/* Actual retail PS1 RAM: 2 MiB. No Xbox RAM upgrade assumed.
   The wasm2c module uses large guest offsets, so its generated memory access
   sites must eventually be routed through these mappings; the stock module
   CANNOT simply be instantiated with this structure yet. */
#define SPYRO_RAM_SIZE  (2u * 1024u * 1024u)
#define SPYRO_SCRATCH_SIZE 1024u
#define SPYRO_MODULE_BASE 0x01000000u
#define SPYRO_STACK_BASE 0x01800000u
#define SPYRO_MODULE_LIMIT (8u * 1024u * 1024u)
#define SPYRO_STACK_LIMIT (8u * 1024u * 1024u)

typedef struct SpyroMemory {
    uint8_t *ram;
    uint8_t *scratch;
    uint8_t *module;
    uint32_t module_size;
    uint8_t *stack;
    uint32_t stack_size;
} SpyroMemory;
void spyro_memory_init(SpyroMemory *m, uint8_t *ram, uint8_t *scratch);
void *spyro_guest_ptr(SpyroMemory *m, uint32_t address, uint32_t length);
/* The caller owns the optional module/stack allocations. These segments are
   not needed until wasm2c integration; do not allocate them for image loading. */
void spyro_memory_set_wasm(SpyroMemory *m,
                           uint8_t *module, uint32_t module_size,
                           uint8_t *stack, uint32_t stack_size);
#endif
