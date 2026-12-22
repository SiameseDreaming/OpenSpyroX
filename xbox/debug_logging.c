/* type-correct open-spyro host.log(u32 level, u32 msg).
 * The message is a NUL-terminated string in GUEST memory. Never use it as
 * a host pointer, never printf it as a format string, and never read across
 * a guest allocation boundary. We keep bounded first/last messages in RAM
 * for the already-working PBKit diagnostic screen. No disk writes.
 *
 * Native upstream: src/native/host/imports.c::w2c_host_log
 * (host_io_log uses levels 0..3 as D/I/W/E).
 */
#ifdef XBOX_logging_HOST_TEST
#include "tests09/mock_abi.h"
#else
#include "guest_module.h"
#include "memory_memory_adapter.h"
#include "wasm-rt.h"
#endif
#include "logging_logging.h"
#include <stdint.h>

#define LOG_MSG_MAX 768u

static char s_first[LOG_MSG_MAX];
static char s_last[LOG_MSG_MAX];
static unsigned s_count;
static unsigned s_level;
static int s_invalid;

unsigned xbox_logging_log_count(void) { return s_count; }
unsigned xbox_logging_log_level(void) { return s_level; }
int xbox_logging_log_invalid(void) { return s_invalid; }
const char *xbox_logging_first_log(void) { return s_first; }
const char *xbox_logging_last_log(void) { return s_last; }

static void copy_text(char *dst, const char *src) {
    unsigned i;
    for (i = 0; i + 1u < LOG_MSG_MAX && src[i]; i++) dst[i] = src[i];
    dst[i] = '\0';
}

/* Return 0 only for invalid/unmapped pointers. Long messages are truncated
 * for display but don't cause a game trap; they do not require additional
 * guest accesses. Embedded control codes are replaced for PBKit safety. */
static int guest_log_text(uint32_t addr, char dst[LOG_MSG_MAX]) {
    unsigned i;
    if (!addr) return 0;
    for (i = 0; i + 1u < LOG_MSG_MAX; ++i) {
        uint64_t ga = (uint64_t)addr + i;
        const uint8_t *p;
        unsigned char c;
        if (!xbox_memory_guest_valid(ga, 1)) { dst[i] = '\0'; return 0; }
        p = xbox_memory_guest_checked(ga, 1);
        c = *p;
        if (!c) { dst[i] = '\0'; return 1; }
        if (c == '\r' || c == '\n' || c == '\t') c = ' ';
        if (c < 32u || c > 126u) c = '?';
        dst[i] = (char)c;
    }
    dst[LOG_MSG_MAX-1u] = '\0';
    return 1;
}

void w2c_host_log(struct w2c_host *host, uint32_t level, uint32_t msg) {
    char text[LOG_MSG_MAX];
    (void)host;
    s_level = level;
    if (!guest_log_text(msg, text)) {
        s_invalid = 1;
        copy_text(s_last, "<INVALID GUEST LOG POINTER>");
        if (s_count == 0) copy_text(s_first, s_last);
        ++s_count;
        xbox_guest_last_import = "log_bad_pointer";
        wasm_rt_trap(WASM_RT_TRAP_UNREACHABLE);
        return;
    }
    if (s_count == 0) copy_text(s_first, text);
    copy_text(s_last, text);
    ++s_count;
}
