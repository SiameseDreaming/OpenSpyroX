#ifndef OPENSPYROX_XBOX_GUEST_MODULE_H
#define OPENSPYROX_XBOX_GUEST_MODULE_H
#include <stdint.h>
#include "psx_memory_xbox.h"
#include "spyro_w.h"

/* Match src/native/host/native_host.h: these are the wasm2c import modules.
   Keep declarations visible to ALL real imported-function definitions. */
struct w2c_env {
    wasm_rt_memory_t memory;
    wasm_rt_funcref_table_t table;
    u32 memory_base;
    u32 table_base;
    u32 stack_pointer;
};
struct w2c_host { int unused; };

/* Do not run the game loop: this probe instantiates once and calls only the
   native_arg_buffer export, which returns the address of an internal buffer. */
typedef struct Xbox_guest_Report {
    int step; /* 0 idle, 1 attempted, 2 instantiated, 3 export returned, negative failure */
    int trap;
    uint32_t export_addr;
    uint32_t table_entries;
    const char *import_called;
} Xbox_guest_Report;

extern volatile const char *xbox_guest_last_import;
const Xbox_guest_Report *xbox_guest_report(void);
void xbox_guest_instantiate_once(SpyroMemory *guest);
#endif
