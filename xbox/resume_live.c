#include "resume_live.h"
#include <string.h>

void xbox_resume_live_reset(Xbox_resume_LiveStats *s) {
    if (s) memset(s, 0, sizeof(*s));
}

int xbox_resume_live_tick(Xbox_resume_LiveStats *s) {
    if (!s) return 0;
    ++s->ticks;
    if (s->disabled) return 0;
    if (((s->ticks - 1u) % XBOX_resume_LIVE_INTERVAL) != 0u) return 0;
    ++s->attempts;
    return 1;
}

void xbox_resume_live_result(Xbox_resume_LiveStats *s, int success,
                        uint32_t framebuffer_hash, uint32_t reason) {
    if (!s) return;
    if (!success) {
        ++s->failures;
        s->last_reason = reason ? reason : 4u;
        if (s->failures >= XBOX_resume_LIVE_MAX_FAILURES) s->disabled=1u;
        return;
    }
    ++s->submitted;
    if (s->has_hash && framebuffer_hash != s->last_hash) ++s->changed;
    s->last_hash = framebuffer_hash;
    s->has_hash = 1u;
    s->last_reason = 0u;
}
