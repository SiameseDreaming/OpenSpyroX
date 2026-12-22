/* Xbox_memory: monitor failed compact guest range checks.
 *
 * The generated i386 game object calls xbox_memory_guest_valid(uint64_t,uint64_t)
 * immediately before its memory-access OOB traps. Linker wrapping lets us
 * record the actual failed address, access size and guest callsite without
 * modifying guest code, memory mappings or trap behaviour.
 *
 * Production i386 shim calls the original validator with byte-identical
 * arguments and preserves its raw EAX return value. A false result is only
 * *recorded*, never changed to true. This remains a strict 64MB Xbox build.
 */
#include "memory_memprobe.h"
#include "probe_trace.h"
static volatile uint32_t xbox_memory_invalids, xbox_memory_a_lo, xbox_memory_a_hi, xbox_memory_n_lo, xbox_memory_n_hi;
static volatile uintptr_t xbox_memory_site;

void xbox_memory_memprobe_reset(void) {
  xbox_memory_invalids = 0; xbox_memory_a_lo = 0; xbox_memory_a_hi = 0; xbox_memory_n_lo = 0; xbox_memory_n_hi = 0; xbox_memory_site = 0;
}
void xbox_memory_record_invalid(uint32_t addr_lo, uint32_t addr_hi,
                           uint32_t len_lo, uint32_t len_hi, uintptr_t callsite) {
  /* Latest invalid check is expected to lead into the shared OOB trap block.
     Record it unconditionally, even if a previous check failed. */
  xbox_memory_a_lo = addr_lo; xbox_memory_a_hi = addr_hi; xbox_memory_n_lo = len_lo; xbox_memory_n_hi = len_hi;
  xbox_memory_site = callsite; ++xbox_memory_invalids;
}
uint32_t xbox_memory_memprobe_failures(void) { return xbox_memory_invalids; }
uint32_t xbox_memory_memprobe_addr_lo(void) { return xbox_memory_a_lo; }
uint32_t xbox_memory_memprobe_addr_hi(void) { return xbox_memory_a_hi; }
uint32_t xbox_memory_memprobe_len_lo(void) { return xbox_memory_n_lo; }
uint32_t xbox_memory_memprobe_len_hi(void) { return xbox_memory_n_hi; }
uintptr_t xbox_memory_memprobe_callsite(void) { return xbox_memory_site; }

/* Linker -wrap:xbox_memory_guest_valid maps __real_* to original.
 * The precise return type is deliberately not assumed by the production shim.
 */
extern uint32_t __real_xbox_memory_guest_valid(uint64_t addr, uint64_t size);

#ifdef XBOX_memory_HOST_TEST
uint32_t __wrap_xbox_memory_guest_valid(uint64_t addr, uint64_t size) {
  uint32_t result = __real_xbox_memory_guest_valid(addr, size);
  /* Host test uses an explicit in-range return PC: actual 32-bit entry shim
     fast-filters using the original guest return address on the stack. */
  xbox_probe_observe_valid(result,(uint32_t)addr,(uint32_t)(addr>>32),
                       (uint32_t)size,(uint32_t)(size>>32),xbox_probe_actor_start+0x4cu);
  if (!(result & 0xffu)) {
    xbox_memory_record_invalid((uint32_t)addr,(uint32_t)(addr>>32),
      (uint32_t)size,(uint32_t)(size>>32),0u);
  }
  return result;
}
#else
#if !defined(__i386__) && !defined(_M_IX86)
#error Xbox_memory guest-validation bridge needs i386 cdecl target
#endif
#if !defined(__GNUC__) && !defined(__clang__)
#error Xbox_memory guest-validation bridge needs clang/GCC x86 inline assembly
#endif
/* At entry: [ESP]=return_pc, +4/+8=addr low/high, +12/+16=size low/high.
   Save EBX; the stack-based argument locations are then +8/+12/+16/+20.
   Deliberately preserve EAX exactly (including upper bits), not bool-cast it.
 */
__attribute__((naked,noinline))
uint32_t __wrap_xbox_memory_guest_valid(uint64_t addr __attribute__((unused)),
                                   uint64_t size __attribute__((unused))) {
  __asm__ volatile(
    "pushl %ebx\n\t"
    "movl %esp, %ebx\n\t"
    "pushl 20(%ebx)\n\t"  /* size high */
    "pushl 16(%ebx)\n\t"  /* size low */
    "pushl 12(%ebx)\n\t"  /* addr high */
    "pushl 8(%ebx)\n\t"   /* addr low */
    "call ___real_xbox_memory_guest_valid\n\t"
    "addl $16, %esp\n\t"
    /* Only actor call-sites invoke the C observer. Preserve EDX since the
       original validator's full return registers must pass through. */
    "pushl %edx\n\t"
    "movl 4(%ebx), %edx\n\t"
    "cmpl _xbox_probe_actor_start, %edx\n\t"
    "jb 2f\n\t"
    "cmpl _xbox_probe_actor_end, %edx\n\t"
    "jae 2f\n\t"
    "popl %edx\n\t"
    "pushl %eax\n\t"
    "pushl %edx\n\t"
    "pushl 4(%ebx)\n\t"  /* guest return PC */
    "pushl 20(%ebx)\n\t" /* size hi */
    "pushl 16(%ebx)\n\t" /* size lo */
    "pushl 12(%ebx)\n\t" /* addr hi */
    "pushl 8(%ebx)\n\t"  /* addr lo */
    "pushl %eax\n\t"     /* raw validator result */
    "call _xbox_probe_observe_valid\n\t"
    "addl $24, %esp\n\t"
    "popl %edx\n\t"
    "popl %eax\n\t"
    "jmp 3f\n\t"
    "2:\n\t"
    "popl %edx\n\t"
    "3:\n\t"
    "testb %al, %al\n\t"
    "jnz 1f\n\t"
    "pushl %eax\n\t"
    "pushl %edx\n\t"
    "pushl 4(%ebx)\n\t"  /* caller's return PC */
    "pushl 20(%ebx)\n\t"
    "pushl 16(%ebx)\n\t"
    "pushl 12(%ebx)\n\t"
    "pushl 8(%ebx)\n\t"
    "call _xbox_memory_record_invalid\n\t"
    "addl $20, %esp\n\t"
    "popl %edx\n\t"
    "popl %eax\n\t"
    "1:\n\t"
    "popl %ebx\n\t"
    "ret\n\t"
  );
}
#endif
