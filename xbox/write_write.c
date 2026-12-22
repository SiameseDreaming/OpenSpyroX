/* Xbox_write: native Open-Spyro host.write(fd, buffer, count).
 * Upstream src/native/host/imports.c forwards these bytes to stdout/stderr.
 * The original Xbox has no connected terminal; capture sanitized, bounded
 * copies for PBKit diagnostics and return the number of consumed bytes.
 * This is NOT a file-write function; disc and save handlers are separate.
 */
#ifdef XBOX_write_HOST_TEST
#include "tests12/mock_abi.h"
#else
#include "guest_module.h"
#include "memory_memory_adapter.h"
#include "wasm-rt.h"
#endif
#include "write_write.h"
#include <stdint.h>

#define XBOX_write_TEXT_MAX 256u
#define XBOX_write_WRITE_CAP (1024u * 1024u)

static char s_xbox_write_first[XBOX_write_TEXT_MAX];
static char s_xbox_write_last[XBOX_write_TEXT_MAX];
static unsigned s_calls;
static unsigned s_total;
static unsigned s_fd;
static unsigned s_bad_ptr;

unsigned xbox_write_write_calls(void) { return s_calls; }
unsigned xbox_write_write_bytes(void) { return s_total; }
unsigned xbox_write_write_last_fd(void) { return s_fd; }
unsigned xbox_write_write_bad_pointer(void) { return s_bad_ptr; }
const char *xbox_write_write_first(void) { return s_xbox_write_first; }
const char *xbox_write_write_last(void) { return s_xbox_write_last; }

static char printable(uint8_t c) {
    return (c >= 32u && c <= 126u) ? (char)c : ' ';
}

/* A complete guest span must be mapped BEFORE dereferencing any bytes.
 * Integer addresses are never used directly as native host pointers. */
uint32_t w2c_host_write(struct w2c_host *h, uint32_t fd,
                        uint32_t addr, uint32_t len) {
    const uint8_t *p;
    unsigned i, n;
    (void)h;
    s_fd = fd;
    if (len == 0u) return 0u;
    if (len > XBOX_write_WRITE_CAP ||
        !xbox_memory_guest_valid((uint64_t)addr, (uint64_t)len)) {
        ++s_bad_ptr;
        wasm_rt_trap(WASM_RT_TRAP_OOB);
        return 0u;
    }
    p = xbox_memory_guest_checked((uint64_t)addr, (uint64_t)len);
    n = len < XBOX_write_TEXT_MAX - 1u ? len : XBOX_write_TEXT_MAX - 1u;
    for (i = 0; i < n; i++) s_xbox_write_last[i] = printable(p[i]);
    s_xbox_write_last[n] = '\0';
    if (s_calls == 0u) {
        for (i = 0; i <= n; i++) s_xbox_write_first[i] = s_xbox_write_last[i];
    }
    if (UINT32_MAX - s_total < len) s_total = UINT32_MAX;
    else s_total += len;
    ++s_calls;
    return len;
}
