#ifndef SPYRO_XBOX_IMAGE_LOADER_H
#define SPYRO_XBOX_IMAGE_LOADER_H
#include <stdint.h>
#include "psx_memory_xbox.h"
#include "data_image.h" /* copied from upstream in ./prepare.sh */
typedef struct SpyroLoadReport {
    uint32_t ranges;
    uint32_t bytes;
    uint32_t first_addr;
    uint32_t last_addr; /* exclusive */
    uint32_t checksum;
    int ok;
} SpyroLoadReport;
/* Copies genuine upstream prelinked game-data ranges into retail-sized RAM.
   Atomic preflight: validation runs before any bytes are written. */
SpyroLoadReport spyro_apply_image(SpyroMemory *mem, const DataImage *image);
#endif
