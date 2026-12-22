/* Xbox_runtime — controlled native game startup, one exported step per Y press.
   This is NOT the gameplay loop. All external imports are type-correct and
   fail closed through the wasm2c trap handler if unexpectedly invoked. */
#include "runtime_module.h"
#include "wasm-rt-impl.h"
#include "memory_memory_adapter.h"
#include <stdint.h>
#include <string.h>

#define TABLE_ELEMENTS 65536u
#define FAKE_WASM_SIZE UINT64_C(0x80800000)
static struct w2c_env environment;
static struct w2c_host host;
static w2c_spyro instance;
static wasm_rt_funcref_t table_entries[TABLE_ELEMENTS];
static Xbox_guest_Report report;

const Xbox_guest_Report *xbox_guest_report(void) { return &report; }

void xbox_guest_instantiate_once(SpyroMemory *guest) {
    wasm_rt_trap_t trap;
    u32 ptr;
    if (report.step != 0) return;
    report.step = 1;
    report.import_called = "none";
    xbox_guest_last_import = "none";
    if (!guest || !guest->ram || !guest->module || !guest->stack) {
        report.step = -1;
        return;
    }
    /* Guard all three memory regions BEFORE any generated function is called. */
    if (!spyro_guest_ptr(guest, 0x80010000u, 16u) ||
        !spyro_guest_ptr(guest, SPYRO_MODULE_BASE, 16u) ||
        !spyro_guest_ptr(guest, SPYRO_STACK_BASE, 16u)) {
        report.step = -2;
        return;
    }
    if ((uint64_t)1 + wasm2c_spyro_min_env_0x5F_indirect_function_table > TABLE_ELEMENTS) {
        report.step = -3;
        return;
    }
    memset(&environment, 0, sizeof(environment));
    memset(&host, 0, sizeof(host));
    memset(&instance, 0, sizeof(instance));
    memset(table_entries, 0, sizeof(table_entries));
    environment.table.data = table_entries;
    environment.table.size = TABLE_ELEMENTS;
    environment.table.max_size = TABLE_ELEMENTS;
    report.table_entries = TABLE_ELEMENTS;
    environment.memory_base = SPYRO_MODULE_BASE;
    environment.table_base = 1;
    environment.stack_pointer = SPYRO_STACK_BASE + SPYRO_STACK_LIMIT;

    /* Only metadata: the patched game uses xbox_memory_guest_checked() and NEVER
       indexes this descriptor's data pointer. We intentionally do not allocate
       a 2 GiB buffer. The Xbox_guest preflight rejects unreviewed direct accesses. */
    environment.memory.data = NULL;
    environment.memory.data_end = NULL;
    environment.memory.page_size = 65536u;
    environment.memory.pages = FAKE_WASM_SIZE / 65536u;
    environment.memory.max_pages = environment.memory.pages;
    environment.memory.size = FAKE_WASM_SIZE;
    environment.memory.is64 = false;

    wasm_rt_init();
    /* WABT 1.0.42's wasm_rt_impl_try() also invokes
       wasm_rt_set_unwind_target(), supplied by the exception runtime.
       Xbox_guest uses only ordinary wasm_rt_trap() traps; the linked
       wasm-rt-impl.c already jumps to g_wasm_rt_jmp_buf. Preserve
       stack-depth bookkeeping and establish that same trap boundary
       without introducing a separate exception-unwind dependency. */
    WASM_RT_SAVE_STACK_DEPTH();
    trap = (wasm_rt_trap_t)WASM_RT_SETJMP(g_wasm_rt_jmp_buf);
    if (trap != WASM_RT_TRAP_NONE) {
        report.step = -4;
        report.trap = (int)trap;
        report.import_called = (const char *)xbox_guest_last_import;
        return;
    }
    wasm2c_spyro_instantiate(&instance, NULL, &environment, &host);
    report.step = 2;
    ptr = w2c_spyro_native_arg_buffer(&instance);
    report.export_addr = ptr;
    if (!xbox_memory_guest_valid((uint64_t)ptr, 1024)) {
        report.step = -5;
    } else {
        report.step = 3;
    }
    g_wasm_rt_jmp_buf.initialized = false;
}

/* After X has instantiated the module (stage 3), each Y press runs exactly
 * ONE next native startup step from Open-Spyro's PC host: first fix up data
 * relocation tables, then call the wasm toolchain's module constructors.
 * Both can touch game RAM, but game loop/rendering/disc entry points remain
 * disabled and unknown host imports trap. A native CPU fault still can freeze
 * the console; the wasm trap boundary is not an OS exception handler. */
void xbox_runtime_advance(void) {
    wasm_rt_trap_t trap;
    int previous = report.step;
    if (previous != 3 && previous != 4) return;

    xbox_guest_last_import = "none";
    report.import_called = "none";
    report.trap = 0;
    WASM_RT_SAVE_STACK_DEPTH();
    trap = (wasm_rt_trap_t)WASM_RT_SETJMP(g_wasm_rt_jmp_buf);
    if (trap != WASM_RT_TRAP_NONE) {
        report.step = (previous == 3) ? -6 : -7;
        report.trap = (int)trap;
        report.import_called = (const char *)xbox_guest_last_import;
        g_wasm_rt_jmp_buf.initialized = false;
        return;
    }
    if (previous == 3) {
        w2c_spyro_0x5F_wasm_apply_data_relocs(&instance);
        report.step = 4;
    } else {
        w2c_spyro_0x5F_wasm_call_ctors(&instance);
        report.step = 5;
    }
    g_wasm_rt_jmp_buf.initialized = false;
}
