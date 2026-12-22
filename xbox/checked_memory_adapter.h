#ifndef OPENSPYROX_XBOX_CHECKED_MEMORY_ADAPTER_H
#define OPENSPYROX_XBOX_CHECKED_MEMORY_ADAPTER_H
#include <stdint.h>
/* Set only when guest worker is parked at the VSync handoff. */
void xbox_checked_memory_fast_set(uint32_t enabled);
uint32_t xbox_checked_memory_fast_enabled(void);
#endif
