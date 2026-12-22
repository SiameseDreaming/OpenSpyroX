/* Xbox_checked: original Xbox_status mapper with a strictly scoped fast checked path.
 * Fast mode is enabled ONLY during a bounded test while worker was parked.
 * No address-space changes; all accesses retain original bounds / OOB traps.
 * Both modes use the same memory map, GP1 shadow and trace counters.
 * Xbox_checked performance improvement is UNPROVEN until compared on hardware.
 *
 * Xbox_status: strict Xbox_debug guest-memory mapper with ONE diagnostic PS1 MMIO
 * exception: exact 32-bit GP1/GPUSTAT at 0x1F801814 (and its KSEG aliases).
 * This is a temporary STATIC STATUS SHADOW, not a GPU implementation:
 * reads return the reset status; writes, if any, merely mutate the shadow.
 * We expose the mutation in diagnostics instead of silently calling this GPU.
 * All OTHER register accesses remain subject to the original OOB trap.
 * Genuine game memory, module and stack mapping are unchanged.
 */
#ifdef XBOX_checked_HOST_TEST
#include "xbox_checked_host_shim.h"
#else
#include "memory_memory_adapter.h"
#include "checked_memory_adapter.h"
#include "debug_trace.h"
#include "status_gpustat.h"
#include "wasm-rt.h"
#endif
#include <stdint.h>
#include <limits.h>

#define XBOX_range_ADAPTER
#include "../range_range.h"
#include "../direct_direct.h"
static SpyroMemory *active_memory;
SpyroMemory *volatile x_direct_memory;
uint32_t x_direct_ram_hits, x_direct_module_hits;

void xbox_direct_direct_set(uint32_t enabled) {
    x_direct_memory = enabled && xbox_checked_memory_fast_enabled() ? active_memory : NULL;
}
/* Worker reads; UI writes while the worker is parked. */
static volatile uint32_t xbox_checked_fast_checked;
void xbox_checked_memory_fast_set(uint32_t enabled) { xbox_checked_fast_checked = enabled ? 1u : 0u; }
uint32_t xbox_checked_memory_fast_enabled(void) { return xbox_checked_fast_checked; }
static volatile uint32_t bad_count, checked_count;
static volatile uint32_t bad_addr, bad_len, bad_caller;
static volatile uint32_t checked_addr, checked_len;
/* Original Xbox is a little-endian x86 machine, matching PS1 MMIO word order. */
static uint32_t gpustat_shadow = XBOX_status_GPUSTAT_RESET;
static uint32_t gpustat_access_count;

static int is_gpu_gp1(uint32_t address, uint32_t length) {
    if (length != 4u) return 0;
    return address == 0x1F801814u || address == 0x9F801814u ||
           address == 0xBF801814u;
}

void xbox_debug_trace_reset(void) {
    bad_count = checked_count = 0;
    bad_addr = bad_len = bad_caller = 0;
    checked_addr = checked_len = 0;
    gpustat_shadow = XBOX_status_GPUSTAT_RESET;
    gpustat_access_count = 0;
}
uint32_t xbox_debug_invalid_count(void) { return bad_count; }
uint32_t xbox_debug_checked_count(void) { return checked_count; }
uint32_t xbox_debug_bad_addr(void) { return bad_addr; }
uint32_t xbox_debug_bad_len(void) { return bad_len; }
uint32_t xbox_debug_bad_caller(void) { return bad_caller; }
uint32_t xbox_debug_last_checked_addr(void) { return checked_addr; }
uint32_t xbox_debug_last_checked_len(void) { return checked_len; }
uint32_t xbox_status_gp1_access_count(void) { return gpustat_access_count; }
uint32_t xbox_status_gp1_shadow_value(void) { return gpustat_shadow; }
int xbox_status_gp1_shadow_changed(void) { return gpustat_shadow != XBOX_status_GPUSTAT_RESET; }

void xbox_memory_attach_memory(SpyroMemory *mem) {
    x_direct_memory = NULL;
    active_memory = mem;
    xbox_range_range_set(0);
    xbox_checked_fast_checked = 0u;
    xbox_debug_trace_reset();
}

int xbox_memory_guest_valid(uint64_t address, uint64_t length) {
    int valid = 0;
    checked_count++;
    checked_addr = (uint32_t)address;
    checked_len = (uint32_t)length;
    if (active_memory && address <= UINT32_MAX && length <= UINT32_MAX) {
        if (is_gpu_gp1((uint32_t)address, (uint32_t)length))
            valid = 1;
        else if (x_range_range)
            valid = x_range_valid(active_memory, (uint32_t)address, (uint32_t)length);
        else
            valid = spyro_guest_ptr(active_memory, (uint32_t)address,
                                    (uint32_t)length) != 0;
    }
    if (!valid) {
        bad_count++;
        bad_addr = (uint32_t)address;
        bad_len = (uint32_t)length;
        bad_caller = (uint32_t)(uintptr_t)__builtin_return_address(0);
    }
    return valid;
}

uint8_t *xbox_memory_guest_checked(uint64_t address, uint64_t length) {
    if (!xbox_checked_fast_checked) {
        /* BASE mode: preserve the exact Xbox_status original for A/B comparison.
         * Original performs a complete guest map lookup in guest_valid(),
         * and then a second lookup to return a pointer on normal RAM paths. */
        if (!xbox_memory_guest_valid(address, length)) {
            bad_caller = (uint32_t)(uintptr_t)__builtin_return_address(0);
            wasm_rt_trap(WASM_RT_TRAP_OOB);
            return 0;
        }
        if (is_gpu_gp1((uint32_t)address, (uint32_t)length)) {
            gpustat_access_count++;
            return (uint8_t *)&gpustat_shadow;
        }
        return (uint8_t *)spyro_guest_ptr(active_memory,
                                          (uint32_t)address, (uint32_t)length);
    }

    /* FAST mode: exact same bounds, shadow MMIO and trace accounting;
     * avoid repeating spyro_guest_ptr() for normal valid guest addresses.
     * Do NOT truncate before validating either 64-bit argument. */
    checked_count++;
    checked_addr = (uint32_t)address;
    checked_len = (uint32_t)length;
    if (active_memory && address <= UINT32_MAX && length <= UINT32_MAX) {
        uint32_t addr32 = (uint32_t)address;
        uint32_t len32 = (uint32_t)length;
        if (is_gpu_gp1(addr32, len32)) {
            gpustat_access_count++;
            return (uint8_t *)&gpustat_shadow;
        }
        {
            uint8_t *result = (uint8_t *)spyro_guest_ptr(active_memory, addr32, len32);
            if (result != 0) return result;
        }
    }
    ++bad_count;
    bad_addr = (uint32_t)address;
    bad_len = (uint32_t)length;
    bad_caller = (uint32_t)(uintptr_t)__builtin_return_address(0);
    wasm_rt_trap(WASM_RT_TRAP_OOB);
    return 0;
}
