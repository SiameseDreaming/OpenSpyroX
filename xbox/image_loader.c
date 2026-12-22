#include "image_loader.h"
#include <string.h>

SpyroLoadReport spyro_apply_image(SpyroMemory *mem, const DataImage *image) {
    SpyroLoadReport r = {0};
    uint32_t checksum = 2166136261u;
    int i;
    if (!image || image->nranges < 0 || image->nranges > 10000 ||
        (image->nranges && !image->ranges)) return r;
    r.first_addr = 0xffffffffu;
    /* Verify *all* ranges before touching RAM (including address overflow). */
    for (i = 0; i < image->nranges; ++i) {
        const DataRange *part = &image->ranges[i];
        if ((part->size && !part->bytes) ||
            !spyro_guest_ptr(mem, part->vram, part->size)) return r;
        if (part->size > UINT32_MAX - r.bytes) return r;
        r.bytes += part->size;
        if (part->vram < r.first_addr) r.first_addr = part->vram;
        if (part->size > UINT32_MAX - part->vram) return r;
        if (part->vram + part->size > r.last_addr)
            r.last_addr = part->vram + part->size;
    }
    /* Actual copy of original game data. No synthetic bytes or PSX executable. */
    for (i = 0; i < image->nranges; ++i) {
        const DataRange *part = &image->ranges[i];
        uint8_t *dst = spyro_guest_ptr(mem, part->vram, part->size);
        uint32_t k;
        if (part->size) memcpy(dst, part->bytes, part->size);
        if (part->size && memcmp(dst, part->bytes, part->size)) return r;
        for (k = 0; k < part->size; ++k) {
            checksum ^= part->bytes[k];
            checksum *= 16777619u;
        }
    }
    r.checksum = checksum;
    r.ranges = (uint32_t)image->nranges;
    r.ok = 1;
    if (!r.ranges) r.first_addr = 0;
    return r;
}
