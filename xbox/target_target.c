#include "target_target.h"
#include <stdint.h>

/* The address is interior to the original 2 MiB PS1 guest RAM.
   Never translate, alias, modify, or bypass original guest access checks. */
#define X_target_TARGET UINT64_C(0x800757B0)
#define X_target_EVENTS 4u
extern uint32_t __real_xbox_memory_guest_valid(uint64_t addr, uint64_t len);
extern uint8_t *__real_xbox_memory_guest_checked(uint64_t addr, uint64_t len);

typedef struct {
    uint32_t pc, tick, addr, len, before, observed_next;
    uint32_t next_pc, next_tick, next_seen;
} TargetAccess;
static volatile TargetAccess events[X_target_EVENTS];
static const uint8_t *word_ptr;
static volatile uint32_t before_image, post_image, total, transitions;
static volatile uint32_t first_old, first_new, first_origin_pc;
static volatile uint32_t first_detect_pc, first_tick;
static uint32_t pending_slot, pending_valid;
static uint32_t read_le32(void) {
    const uint8_t *p=word_ptr;
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static void acquire(void) {
    if (word_ptr) return;
    if (__real_xbox_memory_guest_valid(X_target_TARGET,4u))
        word_ptr=__real_xbox_memory_guest_checked(X_target_TARGET,4u);
}
void xbox_target_target_reset(void) {
    uint32_t i;
    word_ptr=0; before_image=post_image=total=transitions=0;
    first_old=first_new=first_origin_pc=first_detect_pc=first_tick=0;
    pending_slot=pending_valid=0;
    for(i=0;i<X_target_EVENTS;i++) {
        events[i].pc=events[i].tick=events[i].addr=events[i].len=0;
        events[i].before=events[i].observed_next=0;
        events[i].next_pc=events[i].next_tick=events[i].next_seen=0;
    }
}
void xbox_target_target_begin(void) {acquire(); if (word_ptr) before_image=read_le32();}
void xbox_target_target_after_image(void) {acquire(); if(word_ptr) post_image=read_le32();}
void xbox_target_target_checked(uint64_t addr, uint64_t len, uint32_t pc, uint32_t tick) {
    uint32_t v, overlap;
    if (!word_ptr) return;
    /* Snapshot BEFORE this caller receives its checked pointer, then at
       the next checked-accessor call. A changed snapshot only identifies
       an interval: the helper is not necessarily the actual writer. */
    v=read_le32();
    if (pending_valid) {
        volatile TargetAccess *e=&events[pending_slot];
        e->observed_next=v; e->next_pc=pc; e->next_tick=tick;
        e->next_seen=1;
        if (v!=e->before) {
            ++transitions;
            if (transitions==1u) {
                first_old=e->before; first_new=v; first_origin_pc=e->pc;
                first_detect_pc=pc; first_tick=tick;
            }
        }
        pending_valid=0;
    }
    overlap=len>0 && addr<=X_target_TARGET+3u &&
             len<=UINT64_MAX-addr && addr+len>X_target_TARGET;
    if (!overlap) return;
    {
        uint32_t i=total%X_target_EVENTS;
        volatile TargetAccess *e=&events[i];
        e->pc=pc; e->tick=tick; e->addr=(uint32_t)addr;
        e->len=(uint32_t)len; e->before=v;
        e->observed_next=0; e->next_pc=e->next_tick=e->next_seen=0;
        ++total; pending_slot=i; pending_valid=1;
    }
}
static uint32_t idx(uint32_t newest) {
    return newest<X_target_EVENTS && newest<total ? (total-1u-newest)%X_target_EVENTS : X_target_EVENTS;
}
uint32_t xbox_target_target_active(void){return word_ptr!=0;}
uint32_t xbox_target_target_before_image(void){return before_image;}
uint32_t xbox_target_target_post_image(void){return post_image;}
uint32_t xbox_target_target_total(void){return total;}
uint32_t xbox_target_target_transitions(void){return transitions;}
#define X_target_GETTER(suffix,field) uint32_t xbox_target_target_##suffix(uint32_t newest) { \
    uint32_t i=idx(newest); return i==X_target_EVENTS?0u:events[i].field; }
X_target_GETTER(pc,pc)
X_target_GETTER(tick,tick)
X_target_GETTER(addr,addr)
X_target_GETTER(len,len)
X_target_GETTER(pre,before)
X_target_GETTER(next,observed_next)
X_target_GETTER(next_pc,next_pc)
X_target_GETTER(next_tick,next_tick)
X_target_GETTER(next_seen,next_seen)
uint32_t xbox_target_target_first_old(void){return first_old;}
uint32_t xbox_target_target_first_new(void){return first_new;}
uint32_t xbox_target_target_first_origin_pc(void){return first_origin_pc;}
uint32_t xbox_target_target_first_detect_pc(void){return first_detect_pc;}
uint32_t xbox_target_target_first_tick(void){return first_tick;}
