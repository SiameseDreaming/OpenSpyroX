#pragma once
#include "native_blocks.h"
#include "native_prim.h"
/* Used only by the two translated clearing loops. Keep entry/exit,
 * saved registers, unusual loop counts and special regions in wasm2c. */
static inline int clear_list_texture(unsigned addr,unsigned value,unsigned bytes,unsigned step){
    unsigned off=addr-0x80000000u;
    SpyroMemory *m=x_direct_memory;
    if(value || !bytes || bytes%step || off>=SPYRO_RAM_SIZE ||
       bytes>SPYRO_RAM_SIZE-off || !m || !m->ram)return 0;
    zero_audio(m->ram+off,bytes);
    return 1;
}
/* LinkOTPrimitives L10 descends through pairs of main RAM pointers.
 * Resolve the complete remaining list once. Stop before the first tag
 * that needs the general mapper. The original loop resumes on that
 * exact pair, including partial writes or traps in its second store. */
static __attribute__((noinline)) int link_list_texture(unsigned base,unsigned *cursor,
        unsigned *tail,unsigned *pair,unsigned *last,unsigned *hi){
    SpyroMemory *m=x_direct_memory;
    unsigned off=base-0x80000000u,bytes=*cursor-base;
    if(!bytes || bytes%8 || off>=SPYRO_RAM_SIZE || bytes>SPYRO_RAM_SIZE-off ||
       !m || !m->ram || x_live_prim_owner!=m || !x_live_prim_buffer)return 0;
    uint8_t *rows=m->ram+off;
    uint8_t *prim=x_live_prim_buffer;
    while(bytes){
        uint8_t *row=rows+bytes-8;
        unsigned next;
        __builtin_memcpy(&next,row+4,4);
        if(next){
            unsigned dst=*tail-XBOX_primitive_PRIM_BASE;
            if(dst>XBOX_primitive_PRIM_BYTES-3u)return 0;
            /* Preserve the length byte and the original read/write order. */
            __builtin_memcpy(prim+dst,&next,2);
            prim[dst+2]=(uint8_t)(next>>16);
            __builtin_memcpy(tail,row,4);
            __builtin_memset(row,0,8);
        }
        bytes-=8;
        *cursor=*pair=base+bytes;
        *last=next;
        *hi=base+bytes+4;
    }
    return 1;
}
/* Assembly translations save 33 32-bit registers to the same 136-byte
 * context. Bind only owned, stable, ordinary memory. If any part straddles
 * a mapping boundary the original producer executes from its first load. */
static inline uint8_t *context_ptr_texture(SpyroMemory *m,unsigned addr){
    if(!m)return NULL;
    unsigned offset=addr-SPYRO_STACK_BASE;
    if(offset<SPYRO_STACK_LIMIT && m->stack && m->stack_size<=SPYRO_STACK_LIMIT &&
       m->stack_size>=136 && offset<=m->stack_size-136)return m->stack+offset;
    offset=addr-SPYRO_MODULE_BASE;
    if(offset<=SPYRO_MODULE_LIMIT-136 && m->module && m->module_size>=136 &&
       offset<=m->module_size-136)return m->module+offset;
    offset=addr-0x80000000u;
    if(offset<=SPYRO_RAM_SIZE-136 && m->ram)return m->ram+offset;
    return NULL;
}
