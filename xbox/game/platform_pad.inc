/* Preserve the initialization, progress and burst checks for all modes.
 * A long, normally advancing play session has no poll quota. */
#include "controller_padpoll.h"
#include "input_padpoll.h"

static uint32_t x_controller_total, x_controller_tick, x_controller_batch, x_controller_peak, x_controller_guard;
static uint32_t x_controller_init_seen, x_controller_connected, x_controller_buttons, x_controller_tick_seen;

void xbox_input_padpoll_reset(void) {
    x_controller_total=x_controller_tick=x_controller_batch=x_controller_peak=x_controller_guard=0u;
    x_controller_init_seen=x_controller_connected=x_controller_buttons=x_controller_tick_seen=0u;
}

uint32_t xbox_controller_padpoll_step(uint32_t init_seen, uint32_t host_connected,
                            uint32_t host_buttons, uint32_t guest_vblank) {
    if (x_controller_guard) return 0u;
    if (!init_seen) { x_controller_guard=2u; return 0u; }
    if (x_controller_tick_seen && (int32_t)(guest_vblank-x_controller_tick)<0) {
        x_controller_guard=4u; return 0u;
    }
    if (!x_controller_tick_seen || guest_vblank!=x_controller_tick) {
        x_controller_batch=0u;
        x_controller_tick=guest_vblank;
        x_controller_tick_seen=1u;
    }
    if (x_controller_batch>=XBOX_controller_PER_VBLANK_MAX) {
        x_controller_guard=1u; return 0u;
    }
    if (!title_pad.active && x_controller_total>=XBOX_controller_LIFETIME_MAX) {
        x_controller_guard=3u; return 0u;
    }
    ++x_controller_batch;
    if(x_controller_total!=UINT32_MAX)++x_controller_total;
    if (x_controller_batch>x_controller_peak) x_controller_peak=x_controller_batch;
    x_controller_init_seen=1u;
    x_controller_connected=host_connected?1u:0u;
    x_controller_buttons=x_controller_connected?host_buttons:0u;
    return 1u;
}

/* The stable Xbox_input stats API remains available to old diagnostic pages;
 * it now reports the updated, truthful Xbox_controller lifetime and guard. */
uint32_t xbox_input_padpoll_calls(void) { return x_controller_total; }
uint32_t xbox_input_padpoll_guard_reason(void) { return x_controller_guard; }
uint32_t xbox_input_padpoll_init_seen(void) { return x_controller_init_seen; }
uint32_t xbox_input_padpoll_host_connected(void) { return x_controller_connected; }
uint32_t xbox_input_padpoll_host_buttons(void) { return x_controller_buttons; }

uint32_t xbox_controller_padpoll_tick(void) { return x_controller_tick; }
uint32_t xbox_controller_padpoll_batch(void) { return x_controller_batch; }
uint32_t xbox_controller_padpoll_peak(void) { return x_controller_peak; }
uint32_t xbox_controller_padpoll_total(void) { return x_controller_total; }
uint32_t xbox_controller_padpoll_guard(void) { return x_controller_guard; }
