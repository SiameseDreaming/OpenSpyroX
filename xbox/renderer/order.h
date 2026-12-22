#pragma once
#include <stdint.h>
extern uint32_t actorShadow_pause[512],heroShadow_pause[512];
static inline int heroDecal_pause(unsigned id){return id<16384 && (heroShadow_pause[id>>5]&(1u<<(id&31)));}
static inline int isShadow_pause(unsigned id){
    return id<16384 && (actorShadow_pause[id>>5]&(1u<<(id&31)));
}
static inline void markShadow_pause(unsigned id,int shadow){
    uint32_t mask=1u<<(id&31);
    if(shadow)actorShadow_pause[id>>5]|=mask;
    else actorShadow_pause[id>>5]&=~mask;
}
// Both partitions preserve the guest ordering within the group.
typedef struct {uint16_t list[512];unsigned count,next,normal;} Order_pause;
extern Order_pause order_pause;
static inline unsigned packetIndex_pause(Order_pause *o,unsigned ordinal){
    if(ordinal<o->count)return o->list[ordinal];
    while(o->next<o->count && o->list[o->next]==o->normal){o->normal++;o->next++;}
    return o->normal++;
}
