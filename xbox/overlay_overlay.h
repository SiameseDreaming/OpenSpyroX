#ifndef XBOX_overlay_OVERLAY_H
#define XBOX_overlay_OVERLAY_H

#include <stdint.h>
#define XBOX_overlay_MAX_OVERLAY_CALLS 64u

/* Stateful diagnostic bridge for host.overlay_image(slot, dst).
 * Return 0 on success, 1 for a normal upstream-style rejected request,
 * 2 for a safety-budget stop (the wrapper deliberately traps on 2).
 */
void xbox_overlay_overlay_reset(void);
uint32_t xbox_overlay_overlay_apply(uint32_t slot, uint32_t dst);
uint32_t xbox_overlay_overlay_calls(void);
uint32_t xbox_overlay_overlay_successes(void);
uint32_t xbox_overlay_overlay_rejections(void);
uint32_t xbox_overlay_overlay_last_slot(void);
uint32_t xbox_overlay_overlay_last_dst(void);
uint32_t xbox_overlay_overlay_last_result(void);
uint32_t xbox_overlay_overlay_last_reason(void);
int32_t xbox_overlay_overlay_last_index(void);
uint32_t xbox_overlay_overlay_last_vram(void);
uint32_t xbox_overlay_overlay_last_size(void);
uint32_t xbox_overlay_overlay_last_ranges(void);
uint32_t xbox_overlay_overlay_last_copied(void);
uint32_t xbox_overlay_overlay_last_cleared(void);
const char *xbox_overlay_overlay_last_name(void);

#endif
