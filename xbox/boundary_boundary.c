#include "boundary_boundary.h"
#include <limits.h>
int xbox_boundary_mirror_candidate(uint64_t addr, uint64_t length,
                            uint32_t *physical_addr, uint32_t *kseg0_addr) {
    uint32_t a, physical, off;
    if (!physical_addr || !kseg0_addr || !length || length > 0x200000u ||
        addr > UINT32_MAX) return 0;
    a=(uint32_t)addr;
    /* Only ordinary user, cached and uncached PS1 RAM address windows. */
    if (!((a < 0x00800000u) ||
          (a >= 0x80000000u && a < 0x80800000u) ||
          (a >= 0xA0000000u && a < 0xA0800000u))) return 0;
    physical=a & 0x007FFFFFu;
    if (physical < 0x00200000u) return 0; /* first image, not a mirror */
    off=physical & 0x001FFFFFu;
    if (length > UINT64_C(0x200000) - off) return 0;
    *physical_addr=off;
    *kseg0_addr=0x80000000u | off;
    return 1;
}
int xbox_boundary_actor_plus8(uint64_t failed_addr, uint64_t length,
                        uint32_t source_word) {
    return (failed_addr <= UINT32_MAX && length==4u &&
            source_word<=UINT32_MAX-8u &&
            (uint32_t)failed_addr==source_word+8u);
}
