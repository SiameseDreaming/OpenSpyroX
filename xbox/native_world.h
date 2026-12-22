#include "native_prim.h"
#pragma once
#include "native_scalar.h"
#include "worker_profile.h"
extern volatile uint32_t x_wait_fast;
extern uint32_t x_gte_scratch,x_gte_prim,x_wait_scratch,x_wait_prim;
/* Called only from the FAST clone during a fused, profiled worker interval.
 * Maintain the logical scalar and region counters on successful shortcuts. */
static inline __attribute__((always_inline))
uint8_t *x_wait_checked(uint64_t a,uint64_t n){
    SpyroMemory *m=x_direct_memory;
    if(m && a<=UINT32_MAX && n<=UINT32_MAX){
        uint32_t off=(uint32_t)a-0x1f800000u;
        if(off<SPYRO_SCRATCH_SIZE && n<=SPYRO_SCRATCH_SIZE-off && m->scratch){
#ifndef X_live_LEAN
            ++x_wait_scratch; ++x_gte_scratch; ++x_worker_live.scratch;
#endif
            return m->scratch+off;
        }
        /* Common cached RAM reads need no second volatile owner load or
         * module/alias lookup. Only accept a wholly backed span. */
        off=(uint32_t)a-0x80000000u;
        if(off<SPYRO_RAM_SIZE && n<=SPYRO_RAM_SIZE-off && m->ram){
#ifndef X_live_LEAN
            ++x_direct_ram_hits;
#endif
            return m->ram+off;
        }
        if(a>=XBOX_primitive_PRIM_BASE && a<XBOX_primitive_PRIM_END){
            uint8_t *p=x_live_translate(m,(uint32_t)a,(uint32_t)n);
            if(p){
#ifndef X_live_LEAN
                ++x_wait_prim; ++x_gte_prim; ++x_worker_live.primitive;
#endif
                return p;
            }
        }
    }
    return SCALAR_live(a,n);
}

/* Frequently accessed GTE scratch words have a single backing region.
 * Keep the larger alias/primitive/module dispatch out of the inner loop. */
static __attribute__((noinline)) uint8_t *x_live_other(uint64_t addr,uint64_t len){
    if(addr>=XBOX_primitive_PRIM_BASE && addr<XBOX_primitive_PRIM_END && len<=UINT32_MAX){
        uint8_t *p=x_live_translate(x_direct_memory,(uint32_t)addr,(uint32_t)len);
        if(p){
#ifndef X_live_LEAN
            ++x_wait_prim;++x_gte_prim;++x_worker_live.primitive;
#endif
            return p;
        }
    }
    return SCALAR_live(addr,len);
}
/* Reject wide wasm effective addresses before using native i386 offsets. */
static inline __attribute__((always_inline))
uint8_t *x_live_hot(uint64_t addr,uint64_t len){
#ifdef X_live_LEAN
    /* Render kernels use constant widths. Fold the last valid start into
     * one unsigned comparison per region. Never truncate a wasm displacement.
     * In particular, primitive writes from the actor/world loops no longer
     * take an out-of-line miss and reload the volatile memory owner. */
    if(addr<=UINT32_MAX && len && len<=8){
        SpyroMemory *m=x_direct_memory;
        if(m){
            uint32_t a=(uint32_t)addr,n=(uint32_t)len,off=a-0x1f800000u;
            if(off<=SPYRO_SCRATCH_SIZE-n && m->scratch)return m->scratch+off;
            off=a-0x80000000u;
            if(off<=SPYRO_RAM_SIZE-n && m->ram)return m->ram+off;
            off=a-XBOX_primitive_PRIM_BASE;
            if(off<=XBOX_primitive_PRIM_BYTES-n && x_live_prim_buffer && m==x_live_prim_owner)
                return x_live_prim_buffer+off;
        }
    }
#else
    if(addr<=UINT32_MAX && len<=UINT32_MAX){
        uint32_t off=(uint32_t)addr-0x1f800000u,n=(uint32_t)len;
        SpyroMemory *m=x_direct_memory;
        if(off<SPYRO_SCRATCH_SIZE && n<=SPYRO_SCRATCH_SIZE-off && m && m->scratch){
#ifndef X_live_LEAN
            ++x_wait_scratch;++x_gte_scratch;++x_worker_live.scratch;
#endif
            return m->scratch+off;
        }
        off=(uint32_t)addr-0x80000000u;
        if(off<SPYRO_RAM_SIZE && n<=SPYRO_RAM_SIZE-off && m && m->ram){
#ifndef X_live_LEAN
            ++x_direct_ram_hits;
#endif
            return m->ram+off;
        }
    }
#endif
    return x_live_other(addr,len);
}
/* OT chains frequently point directly into the guest primitive arena. */
static inline __attribute__((always_inline))
uint8_t *x_live_ot(uint64_t a,uint64_t n){
#ifdef X_live_LEAN
    /* Dispatch reads overwhelmingly come from the 256 KiB ordering table.
     * Keep the full module, primitive, alias and trap fallback for misses. */
    if(a<=UINT32_MAX && n && n<=8){
        unsigned off=(unsigned)a-(SPYRO_MODULE_BASE+720064u);
        if(off<=262144u-(unsigned)n){
            SpyroMemory *m=x_direct_memory;
            if(m && m->module && m->module_size>=720064u+262144u)
                return m->module+720064u+off;
        }
    }
    return x_live_hot(a,n);
#else
    if(a>=XBOX_primitive_PRIM_BASE && a<XBOX_primitive_PRIM_END && n<=UINT32_MAX){
        uint8_t *p=x_live_translate(x_direct_memory,(uint32_t)a,(uint32_t)n);
        if(p){
#ifndef X_live_LEAN
            ++x_wait_prim;++x_gte_prim;++x_worker_live.primitive;
#endif
            return p;
        }
        return SCALAR_live(a,n);
    }
    return x_live_hot(a,n);
#endif
}

/* Keep the full mapper out of the 421 scratch displacement sites. */
static __attribute__((noinline)) uint8_t *world_miss_live(uint64_t a,unsigned n){
    return x_live_hot(a,n);
}
/* Only for the non-yielding world loop. Keep effective addresses wide,
 * including the displacement. All misses use the original checked mapper. */
static inline __attribute__((always_inline))
uint8_t *world_ptr_live(uint8_t *scratch,unsigned *hits,uint64_t addr,unsigned n){
    (void)hits;
    uint64_t off=addr-0x1f800000ULL;
    if(scratch && off<SPYRO_SCRATCH_SIZE && n<=SPYRO_SCRATCH_SIZE-off){
#ifndef X_live_LEAN
        ++*hits;
#endif
        return scratch+(unsigned)off;
    }
    return world_miss_live(addr,n);
}

/* Generated scratch accesses have a u32 index and constant displacement.
 * Check the index against the remaining bytes before adding. Only misses
 * need the full 64-bit wasm effective address (never wrap the sum). */
static inline __attribute__((always_inline))
uint8_t *world_index_live(uint8_t *scratch,unsigned *hits,uint32_t index,unsigned displacement,unsigned n){
    (void)hits;
    if(scratch && displacement<SPYRO_SCRATCH_SIZE && n<=SPYRO_SCRATCH_SIZE-displacement &&
       index<=SPYRO_SCRATCH_SIZE-displacement-n){
#ifndef X_live_LEAN
        ++*hits;
#endif
        return scratch+(index+displacement);
    }
    return world_miss_live(UINT64_C(0x1f800000)+index+displacement,n);
}

/* Shared by compact, displacement-free render loads. Guest RAM and the
 * primitive arena are adjacent virtual ranges but never share backing.
 * Reject a word straddling the seam even when both ranges are present. */
static inline __attribute__((always_inline))
uint8_t *compact_ptr_live(uint32_t a,unsigned n){
#ifdef X_live_LEAN
    SpyroMemory *m=x_direct_memory;
    if(m && n && n<=8){
        unsigned off=a-0x80000000u;
        if(off<=SPYRO_RAM_SIZE-n && m->ram)return m->ram+off;
        off=a-XBOX_primitive_PRIM_BASE;
        if(off<=XBOX_primitive_PRIM_BYTES-n && m==x_live_prim_owner && x_live_prim_buffer)
            return x_live_prim_buffer+off;
        off=a-0x1f800000u;
        if(off<=SPYRO_SCRATCH_SIZE-n && m->scratch)return m->scratch+off;
    }
    return x_live_other(a,n);
#else
    return x_live_hot(a,n);
#endif
}
