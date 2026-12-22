#pragma once
#include "platform_burst.h"
typedef struct {
    uint32_t compact,scene,format,draw,polls,input,extra,extra_hud,extra_vbl,waits,timeouts,wait_cycles,errors;
} X_coop_UI;
static inline uint32_t x_coop_compact(uint32_t state,uint32_t mode,uint32_t hud){
    return hud && state==X_backend_RUNNING && (mode==X_backend_SKIP || mode==X_backend_BASE);
}
static inline int x_coop_wait_mode(uint32_t state,uint32_t mode,int paused){
    return state==X_backend_RUNNING && mode==X_backend_SKIP && !paused;
}

/* Only use a validated empty park. Input, cancellation and guard handling
 * precede this decision. The UI accounts for a real refresh at each hold. */
static inline int x_live_hold(const X_backend_Burst *b,int paused,int autoplay,int preview,
                            unsigned records,unsigned stop){
    return paused && autoplay && preview && !stop && !records &&
        b->state==X_backend_RUNNING && b->limit==X_sample_CAP && !b->cancel_request &&
        b->empty_streak>0 && b->empty_streak<X_frame_EMPTY_LIMIT;
}
