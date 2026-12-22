#ifndef OPENSPYROX_XBOX_BOUNDARY_BOUNDARY_H
#define OPENSPYROX_XBOX_BOUNDARY_BOUNDARY_H
#include <stdint.h>
/* PS1 first 2 MiB RAM is mirrored through physical addresses 0..0x7fffff.
 * This is a CLASSIFIER ONLY. It does not change host or guest memory mapping.
 * Returns 1 only when a 32-bit PS1 RAM address in one of the three conventional
 * segments is in a repeated 2 MiB window, and the entire access fits inside
 * the same 2 MiB image (no cross-boundary speculative translation).
 */
int xbox_boundary_mirror_candidate(uint64_t addr, uint64_t length,
                            uint32_t *physical_addr, uint32_t *kseg0_addr);
/* Matches the observed actor-pointer chain without dereferencing a pointer. */
int xbox_boundary_actor_plus8(uint64_t failed_addr, uint64_t length,
                        uint32_t source_word);
#endif
