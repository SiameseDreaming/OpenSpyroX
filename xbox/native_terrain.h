#pragma once
/* Only full, non-wrapping ranges in the fixed RAM and scratch mappings.
 * Partial spans and other mappings stay with the scalar translator. */
static inline uint8_t *terrain_span_live(SpyroMemory *m,uint32_t a,uint32_t bytes){
    if(!m || !bytes)return NULL;
    uint32_t off=a-0x80000000u;
    if(off<SPYRO_RAM_SIZE && bytes<=SPYRO_RAM_SIZE-off && m->ram)return m->ram+off;
    off=a-0x1f800000u;
    if(off<SPYRO_SCRATCH_SIZE && bytes<=SPYRO_SCRATCH_SIZE-off && m->scratch)return m->scratch+off;
    return NULL;
}
static inline int terrain_copy_live(uint32_t *src,uint32_t *dst,uint32_t *left,uint32_t *last){
    SpyroMemory *m=x_direct_memory;
    uint32_t n=*left;
    if(!n || (n&3u))return 0;
    uint8_t *from=terrain_span_live(m,*src,n),*to=terrain_span_live(m,*dst,n);
    if(!from || !to)return 0;
    /* Send complete disjoint spans to the Xbox in 32-byte chunks.
     * The guest loop still observes overlapping words in forward order.
     * Test the mapped pointers as two guest regions may share backing. */
    uintptr_t a=(uintptr_t)from,b=(uintptr_t)to;
    uint32_t i=0;
    if(n>=32 && (a>b?a-b:b-a)>=n){
        for(;i<=n-32;i+=32)__builtin_memcpy(to+i,from+i,32);
        if(i==n)__builtin_memcpy(last,from+n-4,4);
    }
    for(;i<n;i+=4){
        uint32_t v;
        __builtin_memcpy(&v,from+i,4);
        __builtin_memcpy(to+i,&v,4);
        *last=v;
    }
    *src+=n;*dst+=n;*left=0;
    return 1;
}
static inline const uint8_t *cull_word_live(SpyroMemory *m,uint32_t a){
    uint32_t off=a-0x80000000u;
    if(m->ram && off<=SPYRO_RAM_SIZE-4)return m->ram+off;
    return span_live(SPYRO_MODULE_BASE,a-SPYRO_MODULE_BASE,4);
}
static inline int terrain_flags_live(w2c_spyro *vm,uint32_t *cursor,uint32_t *x,
                                  uint32_t *shifted,uint32_t *partial,uint32_t *last){
    SpyroMemory *m=x_direct_memory;
    const uint32_t end=528482448u;
    if(!m || !m->scratch || *cursor<0x1f800000u || *cursor>=end ||
       ((end-*cursor)&15u) || end-0x1f800000u>SPYRO_SCRATCH_SIZE)return 0;
    const uint8_t *a=cull_word_live(m,vm->w2c_GOT0x2Edata0x2Einternal0x2Eg_nNativeCullX0);
    const uint8_t *b=cull_word_live(m,vm->w2c_GOT0x2Edata0x2Einternal0x2Eg_nNativeCullX1);
    if(!a || !b)return 0;
    uint32_t lo=(uint32_t)s32g_live(a)<<16,hi=((uint32_t)s32g_live(b)<<16)-33554432u;
    do{
        uint8_t *q=m->scratch+(*cursor-0x1f800000u);
        uint32_t xy=(uint32_t)s32g_live(q);
        *x=xy<<16;*shifted=*x-33554432u;
        *partial=((int32_t)(xy-65536u)<=0) | (((int32_t)(xy-16777216u)>=0)<<1)
               | (((int32_t)*x<=(int32_t)lo)<<2);
        *last=*partial|(((int32_t)*shifted>=(int32_t)hi)<<3);
        q[15]=(uint8_t)*last;
        *cursor+=16;
    }while(*cursor!=end);
    return 1;
}
