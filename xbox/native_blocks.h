#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Only for disjoint, already validated byte ranges in ordinary RAM.
 * Leave MMIO, guest mapping, overlapping moves and GPU pages alone.
 * The stock i386 C library copies one byte per iteration. */
static inline void copy_audio(void *dst,const void *src,size_t bytes){
#if defined(__i386__) || defined(__x86_64__)
    size_t words=bytes>>2;
    __asm__ volatile("cld; rep movsl" : "+D"(dst),"+S"(src),"+c"(words) : : "memory","cc");
    bytes&=3u;
#endif
    if(bytes)memcpy(dst,src,bytes);
}
static inline void zero_audio(void *dst,size_t bytes){
#if defined(__i386__) || defined(__x86_64__)
    size_t words=bytes>>2;
    __asm__ volatile("cld; rep stosl" : "+D"(dst),"+c"(words) : "a"(0u) : "memory","cc");
    bytes&=3u;
#endif
    if(bytes)memset(dst,0,bytes);
}
