/* OpenSpyro Xbox_sync: bounded, Xbox-host frame timing diagnostic bridge.
 *
 * - Mode < 0: frame-count query (approximately 60 counts/second).
 * - Mode == 1: nonblocking scanline-since-last-wait query.
 * - Mode == 0 or 2..4: wait for 1 or N Xbox VBlanks, respectively.
 *
 * This intentionally does not submit game GPU primitives, present a PS1
 * framebuffer, poll PS1 pads, handle audio, or implement full PsyZ timing.
 * The guard prevents a sustained guest VSync loop from monopolizing the
 * diagnostic host indefinitely. The wrapper traps when guard != 0.
 */
#include "sync_vsync.h"

static uint32_t (*vsync_now)(void);
static void (*vsync_wait)(void);
/* The query watchdog measures lack of progress. Either a real wait or
 * a validated display handoff starts a fresh window in live play. */
static uint32_t window_live;
static void progressed_live(void){window_live=0;}
static uint32_t calls, queries, waits, total_vblanks;
static uint32_t base_ms, last_wait_ms, vsync_last_mode_value, last_return, guard;

void xbox_sync_vsync_set_hooks(uint32_t (*now_ms)(void), void (*wait_vblank)(void)) {
    vsync_now = now_ms;
    vsync_wait = wait_vblank;
}

void xbox_sync_vsync_reset(void) {
    progressed_live();
    calls = queries = waits = total_vblanks = 0;
    vsync_last_mode_value = last_return = guard = 0;
    base_ms = last_wait_ms = vsync_now ? vsync_now() : 0;
}

uint32_t xbox_sync_vsync_step(uint32_t mode) {
    uint32_t t, elapsed, frames;
    if (guard) return last_return;
    ++calls;
    vsync_last_mode_value = mode;
    if (!vsync_now || !vsync_wait) {
        guard = 3; /* Missing native Xbox timing hooks. */
        return 0;
    }
    if ((title_pad.active ? ++window_live : calls) > XBOX_sync_MAX_TOTAL_CALLS) {
        guard = 4; /* Guest repeatedly queries timing without yielding. */
        return 0;
    }
    t = vsync_now();
    if ((int32_t)mode < 0) {
        uint32_t ms = t - base_ms;
        ++queries;
        /* Split to avoid overflowing 32-bit multiplication. Approximation. */
        last_return = (ms / 1000u) * 60u + ((ms % 1000u) * 60u) / 1000u;
        return last_return;
    }
    /* Like PsyZ, return approximate 64us scanline periods since last wait. */
    elapsed = t - last_wait_ms;
    last_return = (uint32_t)(uint16_t)((((uint64_t)elapsed * 1000u) / 64u) & 0xffffu);
    if (mode == 1u) {
        ++queries;
        return last_return;
    }
    frames = mode > 1u ? mode : 1u;
    if (frames > XBOX_sync_MAX_WAIT_PER_CALL) {
        guard = 2; /* Unsupported long single wait (fail closed). */
        return 0;
    }
    if (!title_pad.active && total_vblanks + frames > XBOX_sync_MAX_WAITED_VBLANKS) {
        guard = 1; /* Total frame-budget guard. */
        return 0;
    }
    progressed_live();
    ++waits;
    for (uint32_t i = 0; i < frames; ++i) vsync_wait();
    total_vblanks += frames;
    last_wait_ms = vsync_now();
    return last_return;
}

uint32_t xbox_sync_vsync_calls(void) { return calls; }
uint32_t xbox_sync_vsync_query_calls(void) { return queries; }
uint32_t xbox_sync_vsync_wait_calls(void) { return waits; }
uint32_t xbox_sync_vsync_waited_vblanks(void) { return total_vblanks; }
uint32_t xbox_sync_vsync_last_mode(void) { return vsync_last_mode_value; }
uint32_t xbox_sync_vsync_last_return(void) { return last_return; }
uint32_t xbox_sync_vsync_guard_reason(void) { return guard; }
