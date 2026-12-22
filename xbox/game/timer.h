#pragma once
#include "platform_clock.h"
/* Sample the completed wait count even during capped play, so the first
 * virtual query includes the wait spanning the parked mode change.
 * Keep raw and hardware baselines current for the return to real time. */
static inline uint32_t query_clock(Clock_live *c,uint32_t *previous,uint32_t completed,
                                uint32_t raw,uint32_t hardware,int active,int fast){
    uint32_t delta=completed-*previous;
    *previous=completed;
    if(!fast)return query_live(c,raw,hardware,active);
    c->tick=c->ready?c->tick+delta:raw;
    c->ready=1;
    c->live=c->credit=c->waited=0;
    c->raw=raw;
    c->hardware=hardware;
    return c->tick;
}
