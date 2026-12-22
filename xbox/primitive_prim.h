#ifndef OPENSPYROX_XBOX_PRIMITIVE_PRIM_H
#define OPENSPYROX_XBOX_PRIMITIVE_PRIM_H
#include <stdint.h>
#include "psx_memory_xbox.h"

/* Separate native host allocation; NOT a PS1 RAM mirror or extra console RAM. */
#define XBOX_primitive_PRIM_BASE UINT32_C(0x80200000)
#define XBOX_primitive_PRIM_BYTES UINT32_C(0x00100000)
#define XBOX_primitive_PRIM_END (XBOX_primitive_PRIM_BASE + XBOX_primitive_PRIM_BYTES)
#define XBOX_primitive_FRAME_BYTES UINT32_C(0x00080000)

void xbox_primitive_prim_attach(SpyroMemory *owner, uint8_t *buffer, uint32_t size);
void *xbox_primitive_prim_translate(SpyroMemory *owner, uint32_t guest, uint32_t length);
uint32_t xbox_primitive_prim_ready(void);
uint32_t xbox_primitive_prim_requests(void);
uint32_t xbox_primitive_prim_first(void);
uint32_t xbox_primitive_prim_last(void);
#endif
