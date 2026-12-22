#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

/* Only for checked disjoint spans of complete 32-bit words. All callers
 * give an exact constant size. A 36-byte GT3 must never read the first
 * 12 bytes of the next command. Split long moves before LLVM can combine
 * adjacent lengths into a call to NXDK's byte-at-a-time memcpy. */
static inline __attribute__((always_inline)) void block_resident(void *dst,const void *src,unsigned bytes){
#if defined(__clang__) && defined(__i386__)
    unsigned char *to=dst;
    const unsigned char *from=src;
    unsigned i=0;
    #pragma clang loop unroll(full)
    for(;i+16<=bytes;i+=16)__builtin_memcpy_inline(to+i,from+i,16);
    if(bytes&8){__builtin_memcpy_inline(to+i,from+i,8);i+=8;}
    if(bytes&4)__builtin_memcpy_inline(to+i,from+i,4);
#else
    __builtin_memcpy(dst,src,bytes);
#endif
}
/* Variable-length copies are also word sized. Permit unaligned ordinary
 * memory, issue forward stores only, and never read the GPU destination. */
static inline void words_resident(void *dst,const void *src,size_t n){
#if defined(__i386__)
    __asm__ volatile("cld; rep movsl" : "+D"(dst),"+S"(src),"+c"(n) : : "memory","cc");
#else
    __builtin_memcpy(dst,src,4*n);
#endif
}
