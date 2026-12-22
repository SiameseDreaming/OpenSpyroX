#ifndef OPENSPYROX_XBOX_RESUME_LIVE_H
#define OPENSPYROX_XBOX_RESUME_LIVE_H
#include <stdint.h>

/* Capture only every eighth VBlank. Preserve Xbox_sync's 120-VBlank guard.
   Guest execution remains synchronous and non-interactive until its trap. */
#define XBOX_resume_LIVE_INTERVAL 8u
#define XBOX_resume_LIVE_MAX_FAILURES 3u

typedef struct Xbox_resume_LiveStats {
    uint32_t ticks;
    uint32_t attempts;
    uint32_t submitted;
    uint32_t changed;
    uint32_t failures;
    uint32_t last_hash;
    uint32_t last_reason;
    uint32_t has_hash;
    uint32_t disabled;
} Xbox_resume_LiveStats;

void xbox_resume_live_reset(Xbox_resume_LiveStats *s);
/* Return 1 exactly when the caller should attempt a new pbkit presentation. */
int xbox_resume_live_tick(Xbox_resume_LiveStats *s);
/* reason=0 on success, nonzero on failed/unsafe video submission. */
void xbox_resume_live_result(Xbox_resume_LiveStats *s, int success,
                        uint32_t framebuffer_hash, uint32_t reason);
#endif
