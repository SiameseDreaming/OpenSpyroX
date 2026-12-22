/* Xbox_boot — first actual game-entry attempt.
 * This source MUST be included in the SAME translation unit as
 * runtime_module.c: it uses the already-instantiated static wasm2c instance.
 * Existing Xbox_guest fail-closed imports are intentionally unchanged.
 * Game entry can trap or freeze; it is not an implemented game loop.
 */
#include "boot_boot.h"
#include "image_loader.h"
#include "memory_memory_adapter.h"
#include "wasm-rt-impl.h"
#include <string.h>

static unsigned xbox_boot_main_bytes;
static int xbox_boot_return_code;

unsigned xbox_boot_main_data_bytes(void) { return xbox_boot_main_bytes; }
int xbox_boot_exit_code(void) { return xbox_boot_return_code; }

void xbox_boot_advance(SpyroMemory *guest) {
    wasm_rt_trap_t trap;
    if (report.step == 3 || report.step == 4) {
        xbox_runtime_advance();
        return;
    }
    if (report.step == 5) {
        /* Replicate the upstream order: relocations, constructors, then copy
         * main's actual .data/.rodata into PS1 memory. No game disc involved
         * in this step: the bytes are compiled into data_image.obj. */
        static const char disc_hint[] = "D:\\SCUS-94228.cue";
        SpyroLoadReport loaded;
        void *buffer;
        if (!guest || !guest->ram || !guest->module || !guest->stack) {
            report.step = -8;
            return;
        }
        loaded = spyro_apply_image(guest, &g_data_main);
        if (!loaded.ok) {
            report.step = -8;
            return;
        }
        buffer = spyro_guest_ptr(guest, report.export_addr, (uint32_t)sizeof(disc_hint));
        if (!buffer || !xbox_memory_guest_valid(report.export_addr, sizeof(disc_hint))) {
            report.step = -8;
            return;
        }
        /* Path is an Xbox-side placeholder for forthcoming real disc I/O.
         * Do NOT claim disc has been read; fopen remains a trapping import. */
        memcpy(buffer, disc_hint, sizeof(disc_hint));
        xbox_boot_main_bytes = loaded.bytes;
        report.step = 6;
        return;
    }
    if (report.step != 6) return;

    /* Deliberate one-shot call to the real game's entry function. We expect
     * the first unavailable renderer/disc/clock import to trap and report its
     * name. A native access fault or infinite loop is NOT caught here. */
    xbox_guest_last_import = "none";
    report.import_called = "none";
    report.trap = 0;
    report.step = 7; /* entered native_main */
    WASM_RT_SAVE_STACK_DEPTH();
    trap = (wasm_rt_trap_t)WASM_RT_SETJMP(g_wasm_rt_jmp_buf);
    if (trap != WASM_RT_TRAP_NONE) {
        report.step = -9;
        report.trap = (int)trap;
        report.import_called = (const char *)xbox_guest_last_import;
        g_wasm_rt_jmp_buf.initialized = false;
        return;
    }
    xbox_boot_return_code = (int)w2c_spyro_native_main(&instance);
    report.step = 8; /* returned from native_main; very unusual */
    g_wasm_rt_jmp_buf.initialized = false;
}
