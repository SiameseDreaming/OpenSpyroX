/* Xbox_mask GPU state bridge: faithfully record the two mask state bits.
 * This does not draw pixels and is NOT a finished NV2A implementation.
 * Draw_SetMask(set_mask, check_mask) corresponds to GP0(E6h) bit0/bit1.
 * Caller must not interpret this as rendering success.
 */
#include <stdint.h>
#include "mask_mask.h"
struct w2c_env;
static uint32_t mask_calls, set_mask, check_mask, first_set, first_check;
static uint32_t mask_unexpected;
uint32_t xbox_mask_mask_calls(void) { return mask_calls; }
uint32_t xbox_mask_mask_set(void) { return set_mask; }
uint32_t xbox_mask_mask_check(void) { return check_mask; }
uint32_t xbox_mask_mask_first_set(void) { return first_set; }
uint32_t xbox_mask_mask_first_check(void) { return first_check; }
uint32_t xbox_mask_mask_unexpected(void) { return mask_unexpected; }
void w2c_env_Draw_SetMask(struct w2c_env *e, uint32_t set, uint32_t check) {
    (void)e;
    /* The game expects flags (usually 0 or 1). Record raw values too, so
       unexpected inputs are not silently disguised as valid state. */
    if (set > 1u || check > 1u) ++mask_unexpected;
    if (mask_calls == 0u) { first_set = set; first_check = check; }
    set_mask = set;
    check_mask = check;
    ++mask_calls;
}
