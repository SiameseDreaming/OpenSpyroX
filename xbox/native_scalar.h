#pragma once
#include "direct_direct.h"
#include "native_prim.h"
#ifdef X_live_LEAN
/* The worker alone owns these mappings. Accelerate fixed-width scalar
 * operations only. Addresses stay wide until checked, including wasm offsets.
 * All misses (including GP1 and invalid/truncated mappings) take the checked
 * adapter with its original fault reporting. */
static inline __attribute__((always_inline))
uint8_t *scalar_live(uint64_t address,uint64_t length){
    SpyroMemory *m=x_direct_memory;
    if(m && address<=UINT32_MAX && length && length<=8){
        uint32_t a=(uint32_t)address,n=(uint32_t)length;
        uint32_t off=a-0x80000000u;
        if(off<=SPYRO_RAM_SIZE-n && m->ram)return m->ram+off;
        off=a-SPYRO_MODULE_BASE;
        if(off<SPYRO_MODULE_LIMIT && m->module && off<=m->module_size &&
           n<=m->module_size-off)return m->module+off;
        off=a-SPYRO_STACK_BASE;
        if(off<SPYRO_STACK_LIMIT && m->stack && m->stack_size<=SPYRO_STACK_LIMIT &&
           off<=m->stack_size && n<=m->stack_size-off)return m->stack+off;
        off=a-0x1f800000u;
        if(off<=SPYRO_SCRATCH_SIZE-n && m->scratch)return m->scratch+off;
        if(a>=XBOX_primitive_PRIM_BASE && a<XBOX_primitive_PRIM_END){
            uint8_t *p=x_live_translate(m,a,n);
            if(p)return p;
        }
        off=a>=0xa0000000u?a-0xa0000000u:a;
        if(off<=SPYRO_RAM_SIZE-n && m->ram)return m->ram+off;
    }
    return xbox_math_scalar_checked(address,length);
}
#define SCALAR_live scalar_live
#else
#define SCALAR_live xbox_direct_scalar_checked
#endif
