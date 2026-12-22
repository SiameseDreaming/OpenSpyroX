/* Xbox_trap diagnostic: capture raw i386 cdecl trap-entry stack fields.
 *
 * Xbox_frame used __builtin_return_address(0) in an O2 C wrapper. Its CALLSITE
 * landed at a non-call instruction near the end of EmitActorDrawList, so
 * its relationship to the actual trapping instruction was ambiguous.
 *
 * On nxdk/i386 the naked entry shim snapshots [ESP] (native return PC),
 * [ESP+4] (wasm_rt_trap code), and ESP BEFORE any C prologue. It then
 * forwards with an unchanged stack via a tail jump to the original runtime.
 * This is instrumentation only; NO trap is swallowed, rewritten, or resumed.
 */
#include "trap_trap.h"

static volatile uint32_t xbox_trap_hits;
static volatile uint32_t xbox_trap_code;
static volatile uintptr_t xbox_trap_pc, xbox_trap_sp;

void xbox_trap_trace_reset(void) {
    xbox_trap_hits=0;
    xbox_trap_code=0;
    xbox_trap_pc=0;
    xbox_trap_sp=0;
}

#if defined(__GNUC__) || defined(__clang__)
__attribute__((used,noinline))
#endif
void xbox_trap_record_entry(uint32_t code, uintptr_t pc, uintptr_t sp) {
    xbox_trap_code=code;
    xbox_trap_pc=pc;
    xbox_trap_sp=sp;
    ++xbox_trap_hits;
}

extern void __real_wasm_rt_trap(int code);

#if defined(XBOX_trap_HOST_TEST)
/* Portable host-test facade. The production shim is separately compiled
 * and disassembled for i386 COFF by the static assembly preflight. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((noinline))
#endif
void __wrap_wasm_rt_trap(int code) {
    xbox_trap_record_entry((uint32_t)code, (uintptr_t)__builtin_return_address(0), 0);
    __real_wasm_rt_trap(code);
}
#else
#if !defined(__i386__) && !defined(_M_IX86)
#error Xbox_trap native trap boundary requires x86 32-bit cdecl
#endif
#if !defined(__clang__) && !defined(__GNUC__)
#error Xbox_trap native trap boundary requires clang/GCC-style x86 assembly
#endif
/* Windows i386 COFF C symbols carry a leading underscore. Thus:
 *   xbox_trap_record_entry    -> _xbox_trap_record_entry
 *   __real_wasm_rt_trap    -> ___real_wasm_rt_trap
 * -wrap:wasm_rt_trap resolves __real to the original wasm_rt_trap.
 */
__attribute__((naked,noinline))
void __wrap_wasm_rt_trap(int code __attribute__((unused))) {
    __asm__ volatile(
        "movl (%esp), %edx\n\t"  /* caller return PC */
        "movl 4(%esp), %ecx\n\t" /* trap enum */
        "movl %esp, %eax\n\t"  /* entry SP */
        "pushl %eax\n\t"      /* arg 3: sp */
        "pushl %edx\n\t"      /* arg 2: pc */
        "pushl %ecx\n\t"      /* arg 1: code */
        "call _xbox_trap_record_entry\n\t"
        "addl $12, %esp\n\t"
        "jmp ___real_wasm_rt_trap\n\t"
    );
}
#endif
uint32_t xbox_trap_trace_hits(void) { return xbox_trap_hits; }
uint32_t xbox_trap_trace_code(void) { return xbox_trap_code; }
uintptr_t xbox_trap_trace_pc(void) { return xbox_trap_pc; }
uintptr_t xbox_trap_trace_sp(void) { return xbox_trap_sp; }
uintptr_t xbox_trap_trace_wrapper(void) { return (uintptr_t)&__wrap_wasm_rt_trap; }
