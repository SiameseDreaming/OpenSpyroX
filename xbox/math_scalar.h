#ifndef XBOX_math_SCALAR_H
#define XBOX_math_SCALAR_H
#include <stdint.h>
uint8_t *xbox_math_scalar_checked(uint64_t address, uint64_t length);
void xbox_math_scalar_set(uint32_t fused);
uint32_t xbox_math_scalar_calls(void);
#endif
