
#ifndef XBOX_actor_ACTOR_H
#define XBOX_actor_ACTOR_H
#include <stdint.h>
void xbox_actor_reset(void);
uint32_t xbox_actor_actor_base(void);
uint32_t xbox_actor_target_pc(void);
uint32_t xbox_actor_actor_reads(void);
uint32_t xbox_actor_actor_addr(uint32_t newest);
uint32_t xbox_actor_actor_word(uint32_t newest);
uint32_t xbox_actor_actor_pc(uint32_t newest);
uint32_t xbox_actor_edge_count(void);
uint32_t xbox_actor_edge_source(void);
uint32_t xbox_actor_edge_word(void);
uint32_t xbox_actor_edge_pc(void);
#ifdef XBOX_actor_HOST_TEST
void xbox_actor_test_observe(uint32_t addr, uint32_t value, uint32_t pc);
#endif
#endif
