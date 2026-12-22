#include "../worker_profile.h"
#include "math_scalar.h"
#include "memory_memory_adapter.h"
#include "wasm-rt.h"

/* Only the guest worker increments this. The UI snapshots it while parked. */
#include "../direct_direct.h"
volatile uint32_t x_gte_fast;
uint32_t x_gte_scratch,x_gte_prim;
static uint32_t scalar_calls;
static volatile uint32_t scalar_fused;
void xbox_math_scalar_set(uint32_t fused) { scalar_fused = fused != 0; }
uint32_t xbox_math_scalar_calls(void) { return scalar_calls; }

uint8_t *xbox_math_scalar_checked(uint64_t address, uint64_t length) {
    ++scalar_calls;
    if (!scalar_fused && !xbox_memory_guest_valid(address, length))
        wasm_rt_trap(WASM_RT_TRAP_OOB);
    if (x_gte_fast && scalar_fused && address<=UINT32_MAX && length<=UINT32_MAX) {
        SpyroMemory *m=x_direct_memory;
        uint32_t a=(uint32_t)address,n=(uint32_t)length,off=a-0x1f800000u;
        /* The attached worker owns this allocation. Keep the original
           adapter on any miss, including wrapped and truncated spans. */
        uint32_t stack_off=a-SPYRO_STACK_BASE;
        if(m && m->stack && stack_off<SPYRO_STACK_LIMIT &&
           m->stack_size<=SPYRO_STACK_LIMIT && stack_off<=m->stack_size &&
           n<=m->stack_size-stack_off){
            if(x_worker_enabled)++x_worker_live.stack;
            return m->stack+stack_off;
        }
        uint8_t *p=NULL;
        if(m && off<SPYRO_SCRATCH_SIZE && n<=SPYRO_SCRATCH_SIZE-off && m->scratch){
            p=m->scratch+off;
            ++x_gte_scratch;
        }else if(m && a>=XBOX_primitive_PRIM_BASE && a<XBOX_primitive_PRIM_END){
            p=xbox_primitive_prim_translate(m,a,n);
            if(p) ++x_gte_prim;
        }
        if(p){
            if(x_worker_enabled) x_worker_fallback(address,length);
            return p;
        }
    }
    /* The FAST checked adapter validates both full-width arguments, ownership,
     * bounds and exact GP1 aliases. It traps before memcpy on any fault. */
    if (x_worker_enabled) {
        uint8_t *p=xbox_memory_guest_checked(address, length);
        x_worker_fallback(address, length);
        return p;
    }
    return xbox_memory_guest_checked(address, length);
}
