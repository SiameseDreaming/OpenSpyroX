#pragma once
#include <stdint.h>
/* Worker-owned until the semaphore park. A query marks the packet count
 * it observed. Neither the query nor a command-buffer flush can present. */
typedef struct {
    uint32_t query_at,display_parks,nonempty,unflushed,unpaced,invalid,pad_pending,pad_updates,carries,motion_buttons;
} X_live_Swap;
extern X_live_Swap x_live_swap;
void x_live_display_park(void);
static inline void x_live_timing(X_live_Swap *s,uint32_t mode,uint32_t count){
    if((int32_t)mode<0)s->query_at=count;
    else if(mode!=1)s->query_at=0;
}
static inline int x_live_swap_ready(X_live_Swap *s,unsigned active,unsigned count,
        unsigned flushes,unsigned pending,unsigned x,unsigned y,unsigned rgb24,unsigned bad){
    unsigned queried=s->query_at;
    s->query_at=0; /* consume on every display origin update */
    if(!active || !count)return 0;
    ++s->nonempty;
    if(bad || rgb24 || x>=1024 || y>=512 || (x&1)){++s->invalid;return 0;}
    if(pending || !flushes){++s->unflushed;return 0;}
    if(queried!=count){++s->unpaced;return 0;}
    ++s->display_parks;
    return 1;
}
/* Pad poll limits apply to each completed presentation interval, including
 * display parks. Guest VSync state is never advanced by a host handoff. */
static inline uint32_t x_live_poll_epoch(const X_live_Swap *s,uint32_t waited){
    return waited+s->display_parks;
}
