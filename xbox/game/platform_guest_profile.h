#ifndef OPENSPYROX_XBOX_GAME_PLATFORM_GUEST_PROFILE_H
#define OPENSPYROX_XBOX_GAME_PLATFORM_GUEST_PROFILE_H
#include <stdint.h>
/* Read only when the game worker is PARKED at VSync. */
#define X_checked_SAMPLING_MASK 127u  /* one out of 128 checked guest accesses */
#define X_checked_SLOTS 256u
#define X_checked_PROFILE_VERSION 1u

typedef struct {
    uint32_t pc;             /* return address of guest-checked caller */
    uint32_t samples;
    uint64_t wrapper_cycles; /* sampled inclusive wrapper costs; NOT game function time */
} X_checked_Entry;
typedef struct {
    uint32_t total_checked_calls;
    uint32_t samples;
    uint32_t collisions; /* distinct sampled PCs that could not fit in table */
    X_checked_Entry entries[X_checked_SLOTS];
} X_checked_Profile;

void xbox_checked_guest_reset(void);
void xbox_checked_guest_enable(int enabled);
void xbox_checked_guest_tick(void);
int xbox_checked_guest_should_sample(void);
void xbox_checked_guest_record(uint32_t pc, uint64_t inclusive_cycles);
const X_checked_Profile *xbox_checked_guest_snapshot(void);
#endif
