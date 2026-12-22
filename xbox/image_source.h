#ifndef XBOX_image_SOURCE_H
#define XBOX_image_SOURCE_H
#include <stdint.h>
void xbox_image_reset(void);
uint32_t xbox_image_source_pc(void);
uint32_t xbox_image_fail_pc(void);
uint32_t xbox_image_source_reads(void);
uint32_t xbox_image_boundary_reads(void);
uint32_t xbox_image_source_addr(uint32_t newest);
uint32_t xbox_image_source_word(uint32_t newest);
uint32_t xbox_image_source_return_pc(uint32_t newest);
#ifdef XBOX_actor_HOST_TEST
void xbox_image_test_observe(uint32_t addr,uint32_t word,uint32_t pc);
#endif
#endif
