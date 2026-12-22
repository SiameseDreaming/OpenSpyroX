#ifndef XBOX_memory_MEMORY_ADAPTER_H
#define XBOX_memory_MEMORY_ADAPTER_H
#include <stdint.h>
#include <stddef.h>
#include "psx_memory_xbox.h"
/* The checked access paths are called by the RECOMPILED game C, not just
 * the host's image loader. All addresses are guest *byte offsets*. */
void xbox_memory_attach_memory(SpyroMemory *mem);
int xbox_memory_guest_valid(uint64_t address, uint64_t length);
uint8_t *xbox_memory_guest_checked(uint64_t address, uint64_t length);
#endif
