#pragma once
#include <stdint.h>
/* UI publishes only at a semaphore park. No worker access to pbkit.
 * The clock is continuous on scene changes and wraps like a u32 VBlank
 * counter. All positive waits, guard checks and pad IRQs still execute. */
typedef struct {
    uint32_t ready,live,raw,hardware,tick,queries,credit,waited,reused;
} Clock_live;
static inline uint32_t query_live(Clock_live *c,uint32_t legacy,uint32_t hardware,int active){
    if(!c->ready){c->ready=1;c->tick=legacy;}
    else if(active && c->live){
        uint32_t delta=hardware-c->hardware;
        if(c->waited && c->credit){
            /* The second real guest wait has completed. */
            delta+=c->credit;c->credit=0;
        }else if(c->waited && delta>=2 && delta<=4){
            /* A flip may cover both refreshes during the first guest wait.
             * Expose one now, the remainder after the next callback, so the
             * two pad samples and the animation clock remain at 60 Hz. */
            c->credit=delta-1;delta=1;
        }
        c->tick+=delta;
    }else{
        c->credit=0;
        c->tick+=legacy-c->raw;
    }
    c->hardware=hardware;c->raw=legacy;c->live=!!active;c->waited=0;
    if(active)c->queries++;
    return c->tick;
}
static inline int paid_hold_live(const Clock_live *c,unsigned route,unsigned streak){
    return (route==1 || route==5) && streak==1 && c->live && c->credit;
}
/* At the first empty handoff the worker has already executed the guest
 * wait. Only reuse a fresh, unconsumed hardware tick from this same flip.
 * A just-reached tick can be published before the next worker resume.
 * If exactly two ticks elapsed before this park, query_live exposes one
 * and keeps the second for the next real callback. Older ticks, already
 * published ticks and paid credits cannot be reused here. */
static inline int elapsed_texture(const Clock_live *clock,unsigned last,unsigned now,
                             unsigned published,unsigned streak){
    return streak==1 && clock->live && !clock->credit &&
           published==last && clock->hardware==last && (now-last==1u || now-last==2u);
}
extern Clock_live refresh_live;
extern uint32_t published_live,align_live;
