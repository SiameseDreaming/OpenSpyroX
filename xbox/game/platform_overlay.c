/* Xbox_overlay: bounded implementation of upstream host.overlay_image(slot, dst).
 * This is game data initialisation, NOT code injection or emulation.
 * The upstream implementation checks the overlay WAD slot and destination,
 * zeroes the entire overlay image region (including .text), and restores
 * embedded .rodata/.data ranges from the generated DataImage metadata.
 * The recompiled game code remains in the existing wasm2c module.
 *
 * Protects the stock 64 MiB Xbox by using only existing 2 MiB PS1 RAM and
 * bounded metadata; no additional overlay-sized allocation is required.
 */
#include "overlay_overlay.h"
#include <stdint.h>
#include <string.h>
#ifndef XBOX_overlay_HOST_TEST
#include "image_loader.h"       /* DataImage, DataRange and linked game data */
#include "memory_memory_adapter.h" /* xbox_memory_guest_checked */
#else
extern uint8_t *xbox_memory_guest_checked(uint64_t address, uint64_t length);
/* Host-test fixture provides DataImage, DataRange and g_data_overlays. */
#endif

#define XBOX_overlay_PS1_RAM_BYTES (2u * 1024u * 1024u)
#define XBOX_overlay_MAX_RANGES 1024

enum {
    XBOX_overlay_OK = 0,
    XBOX_overlay_NO_SLOT = 1,
    XBOX_overlay_DST_MISMATCH = 2,
    XBOX_overlay_BAD_RANGES = 3,
    XBOX_overlay_BAD_ADDRESS = 4,
    XBOX_overlay_OVER_BUDGET = 5
};

static uint32_t budgetTick_overlay,burst_overlay;
static uint32_t xbox_overlay_ncalls, xbox_overlay_nsuccess, xbox_overlay_nreject;
static uint32_t xbox_overlay_slot, xbox_overlay_dst, xbox_overlay_result, xbox_overlay_reason;
static uint32_t xbox_overlay_vram, xbox_overlay_size, xbox_overlay_nranges;
static uint32_t xbox_overlay_copied, xbox_overlay_cleared;
static int32_t xbox_overlay_index;
static const char *xbox_overlay_name;

static int xbox_overlay_in_ps1_ram(uint32_t vaddr, uint32_t size) {
    uint32_t high = vaddr & 0xE0000000u;
    uint32_t phys = vaddr & 0x1FFFFFFFu;
    /* The generated overlay images live in ordinary PS1 RAM, not IO or scratch. */
    return (high == 0u || high == 0x80000000u || high == 0xA0000000u) &&
           phys < XBOX_overlay_PS1_RAM_BYTES &&
           size <= XBOX_overlay_PS1_RAM_BYTES - phys;
}

static uint32_t xbox_overlay_reject(uint32_t why, uint32_t result) {
    xbox_overlay_reason = why;
    xbox_overlay_result = result;
    ++xbox_overlay_nreject;
    return result;
}

void xbox_overlay_overlay_reset(void) {
    budgetTick_overlay=burst_overlay=0;
    xbox_overlay_ncalls = xbox_overlay_nsuccess = xbox_overlay_nreject = 0;
    xbox_overlay_slot = xbox_overlay_dst = xbox_overlay_result = xbox_overlay_reason = 0;
    xbox_overlay_vram = xbox_overlay_size = xbox_overlay_nranges = 0;
    xbox_overlay_copied = xbox_overlay_cleared = 0;
    xbox_overlay_index = -1;
    xbox_overlay_name = "none";
}

uint32_t xbox_overlay_overlay_apply(uint32_t slot, uint32_t dst) {
    const DataImage *img = 0;
    uint32_t total = 0;
    int i, j;
    xbox_overlay_slot = slot;
    xbox_overlay_dst = dst;
    xbox_overlay_vram = xbox_overlay_size = xbox_overlay_nranges = 0;
    xbox_overlay_copied = xbox_overlay_cleared = 0;
    xbox_overlay_index = -1;
    xbox_overlay_name = "none";
    /* Total requests remain visible to diagnostics. Time queries do not
     * advance this counter, so a tight overlay loop still traps on #65. */
    uint32_t tick=xbox_sync_vsync_waited_vblanks();
    if(tick!=budgetTick_overlay){budgetTick_overlay=tick;burst_overlay=0;}
    ++xbox_overlay_ncalls;
    if (burst_overlay >= XBOX_overlay_MAX_OVERLAY_CALLS)
        return xbox_overlay_reject(XBOX_overlay_OVER_BUDGET, 2);
    ++burst_overlay;
    if (g_data_overlay_count < 0 || g_data_overlay_count > 256)
        return xbox_overlay_reject(XBOX_overlay_BAD_RANGES, 1);
    for (i = 0; i < g_data_overlay_count; ++i) {
        if (g_data_overlays[i].wad_slot == (int)slot) {
            img = &g_data_overlays[i];
            xbox_overlay_index = i;
            xbox_overlay_vram = img->vram;
            xbox_overlay_size = img->size;
            xbox_overlay_nranges = (uint32_t)img->nranges;
            xbox_overlay_name = img->name ? img->name : "unnamed";
            break;
        }
    }
    if (!img) return xbox_overlay_reject(XBOX_overlay_NO_SLOT, 1);
    if (img->vram != dst) return xbox_overlay_reject(XBOX_overlay_DST_MISMATCH, 1);
    if (img->nranges < 0 || img->nranges > XBOX_overlay_MAX_RANGES ||
        (img->nranges > 0 && !img->ranges) || img->size == 0)
        return xbox_overlay_reject(XBOX_overlay_BAD_RANGES, 1);
    if (!xbox_overlay_in_ps1_ram(img->vram, img->size))
        return xbox_overlay_reject(XBOX_overlay_BAD_ADDRESS, 1);
    /* Validate EVERY range before any write to guest RAM. */
    for (j = 0; j < img->nranges; ++j) {
        const DataRange *r = &img->ranges[j];
        uint32_t delta;
        if (!r->bytes && r->size)
            return xbox_overlay_reject(XBOX_overlay_BAD_RANGES, 1);
        if (r->vram < img->vram)
            return xbox_overlay_reject(XBOX_overlay_BAD_RANGES, 1);
        delta = r->vram - img->vram;
        if (delta > img->size || r->size > img->size - delta)
            return xbox_overlay_reject(XBOX_overlay_BAD_RANGES, 1);
        if (!xbox_overlay_in_ps1_ram(r->vram, r->size))
            return xbox_overlay_reject(XBOX_overlay_BAD_ADDRESS, 1);
        total += r->size; /* each size <= 2 MiB, nranges <= 1024 */
    }
    {
        uint8_t *base = xbox_memory_guest_checked((uint64_t)img->vram,
                                             (uint64_t)img->size);
        if (!base) return xbox_overlay_reject(XBOX_overlay_BAD_ADDRESS, 1);
        memset(base, 0, img->size);
        for (j = 0; j < img->nranges; ++j) {
            const DataRange *r = &img->ranges[j];
            if (r->size) {
                /* Guest aliases have been checked; offsets stay within img. */
                memcpy(base + (r->vram - img->vram), r->bytes, r->size);
            }
        }
    }
    xbox_overlay_cleared = img->size;
    xbox_overlay_copied = total;
    xbox_overlay_reason = XBOX_overlay_OK;
    xbox_overlay_result = 0;
    ++xbox_overlay_nsuccess;
    return 0;
}

uint32_t xbox_overlay_overlay_calls(void) { return xbox_overlay_ncalls; }
uint32_t xbox_overlay_overlay_successes(void) { return xbox_overlay_nsuccess; }
uint32_t xbox_overlay_overlay_rejections(void) { return xbox_overlay_nreject; }
uint32_t xbox_overlay_overlay_last_slot(void) { return xbox_overlay_slot; }
uint32_t xbox_overlay_overlay_last_dst(void) { return xbox_overlay_dst; }
uint32_t xbox_overlay_overlay_last_result(void) { return xbox_overlay_result; }
uint32_t xbox_overlay_overlay_last_reason(void) { return xbox_overlay_reason; }
int32_t xbox_overlay_overlay_last_index(void) { return xbox_overlay_index; }
uint32_t xbox_overlay_overlay_last_vram(void) { return xbox_overlay_vram; }
uint32_t xbox_overlay_overlay_last_size(void) { return xbox_overlay_size; }
uint32_t xbox_overlay_overlay_last_ranges(void) { return xbox_overlay_nranges; }
uint32_t xbox_overlay_overlay_last_copied(void) { return xbox_overlay_copied; }
uint32_t xbox_overlay_overlay_last_cleared(void) { return xbox_overlay_cleared; }
const char *xbox_overlay_overlay_last_name(void) { return xbox_overlay_name; }
