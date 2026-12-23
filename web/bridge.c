// Give the existing converter a memory-backed disc and two seekable outputs.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "pack_assets.h"
#include "layout.h"
#include <string.h>
static const uint8_t base[] = {
#ifdef OPENSPYROX_XEMU
#embed "../build/web-xemu/template.dat"
#else
#embed "../build/web/template.dat"
#endif
};
_Static_assert(sizeof(base) == IMAGE_SIZE, "template size");

int reconstruct(const uint8_t *, uint8_t *);
int convert_pack(FILE *, FILE *, FILE *, void (*)(unsigned));

__attribute__((import_module("builder"),import_name("write")))
extern void emit(unsigned file, unsigned offset, const char *data, unsigned size);
__attribute__((import_module("builder"),import_name("progress")))
extern void progress(unsigned page);

typedef struct { unsigned file, offset; } Output;
static ssize_t write_output(void *cookie, const char *data, size_t size) {
    Output *out = cookie;
    if (size > length_pack(out->file) - out->offset) return -1;
    if (size) emit(out->file, out->offset, data, size);
    out->offset += size;
    return size;
}
static int seek_output(void *cookie, off_t *offset, int whence) {
    Output *out = cookie;
    if (whence != SEEK_SET || *offset < 0 || *offset > length_pack(out->file)) return -1;
    out->offset = *offset;
    return 0;
}
#define EXPORT(name) __attribute__((export_name(#name)))
EXPORT(discSize) unsigned disc_size(void) { return TOTAL_PACK; }
EXPORT(discHash) const uint8_t *disc_hash(void) { return disc_pack; }
EXPORT(pages) unsigned pages(void) { return PAGES_PACK; }
EXPORT(allocate) void *allocate(void) { return malloc(TOTAL_PACK + IMAGE_SIZE); }
EXPORT(imageSize) unsigned image_size(void) { return IMAGE_SIZE; }
EXPORT(convert) int convert(uint8_t *disc) {
    memcpy(disc + TOTAL_PACK, base, IMAGE_SIZE);
    if (!reconstruct(disc, disc + TOTAL_PACK)) return 0;
    cookie_io_functions_t ops = {.write=write_output, .seek=seek_output};
    Output data = {0}, audio = {.file=1};
    FILE *in = fmemopen(disc, TOTAL_PACK, "rb");
    FILE *out = fopencookie(&data, "w", ops);
    FILE *pcm = fopencookie(&audio, "w", ops);
    if (!in || !out || !pcm) return 0;
    int ok = convert_pack(in, out, pcm, progress);
    return ok && !fclose(in) && !fclose(out) && !fclose(pcm);
}
