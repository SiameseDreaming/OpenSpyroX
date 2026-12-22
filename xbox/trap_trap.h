#ifndef XBOX_trap_TRAP_H
#define XBOX_trap_TRAP_H
#include <stdint.h>
/* Only read after guest worker has stopped/joined. WABT trap longjmps out
 * of the worker; no attempt to continue guest execution after the trap. */
void xbox_trap_trace_reset(void);
uint32_t xbox_trap_trace_hits(void);
uint32_t xbox_trap_trace_code(void);
uintptr_t xbox_trap_trace_pc(void);
uintptr_t xbox_trap_trace_sp(void);
uintptr_t xbox_trap_trace_wrapper(void);
#endif
