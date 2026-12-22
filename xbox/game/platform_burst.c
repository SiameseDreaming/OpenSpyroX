#include "platform_burst.h"
#include <string.h>
void x_backend_init(X_backend_Burst *b){memset(b,0,sizeof(*b));}
int x_backend_arm(X_backend_Burst *b,uint32_t mode){
    if(b->state!=X_backend_IDLE || (mode!=X_backend_BASE && mode!=X_backend_SKIP))return 0;
    b->limit=X_backend_FRAMES;b->mode=mode; b->state=X_backend_ARMED;return 1;
}
int x_health_extend(X_backend_Burst *b){
    if(b->state!=X_backend_ARMED || (b->mode!=X_backend_SKIP && b->mode!=X_backend_BASE) || b->limit!=X_backend_FRAMES)return 0;
    /* Left and Down choose the candidate only. Both long runs use FAST scheduling. */
    b->tex8=(b->mode==X_backend_SKIP);
    b->mode=X_backend_SKIP;
    b->limit=X_health_CAP;
    return 1;
}
int x_sample_flight(X_backend_Burst *b){
    if(b->mode!=X_backend_SKIP || !x_health_extend(b))return 0;
    b->limit=X_sample_CAP;
    return 1;
}
int x_backend_begin(X_backend_Burst *b,uint32_t yielded){
    if(b->state!=X_backend_ARMED)return 0;
    b->start_yield=b->last_yield=yielded;
    b->last_total_skips=0;b->count=0;
    b->state=X_backend_RUNNING;return 1;
}
/* Only called on a parked FLIGHT yield with zero capture records.
 * elapsed spans the last completed frame through this park (wrap-safe).
 * Never advance the frame index or wall-clock anchor on an empty yield. */
uint32_t x_frame_empty(X_backend_Burst *b,uint32_t yielded,uint32_t accepted,
                    uint32_t capture_fault,uint32_t wait_error,uint32_t work_ms,uint32_t elapsed){
    if(b->state!=X_backend_RUNNING || b->limit!=X_sample_CAP || yielded!=b->last_yield+1u ||
       capture_fault || accepted!=b->accepted_at_frame)return 1;
    if(wait_error)return 8;
    b->last_yield=yielded;
    ++b->empty_total;
    if(++b->empty_streak>b->empty_peak)b->empty_peak=b->empty_streak;
    b->empty_total_ms+=elapsed-b->empty_ms;
    b->empty_ms=elapsed;
    if(work_ms>3000u || elapsed>5000u)return 3;
    if(b->cancel_request)return 4;
    return b->empty_streak>=X_frame_EMPTY_LIMIT?9u:0u;
}
int x_backend_record(X_backend_Burst *b,X_backend_Sample s,uint32_t total_skips){
    if(b->title && b->state==X_backend_RUNNING && b->limit==X_sample_CAP &&
       b->count==X_sample_CAP && s.yielded>b->last_yield)b->count=0;
    if(b->state!=X_backend_RUNNING || b->count>=X_sample_CAP || b->count>=b->limit || s.yielded==b->last_yield)
        return 0;
    if(s.yielded < b->last_yield){b->state=X_backend_CANCELLED;return 0;}
    s.skipped=total_skips-b->last_total_skips;
    b->last_total_skips=total_skips;
    b->last_yield=s.yielded;
    s.empty_before=b->empty_streak;
    s.empty_ms=b->empty_ms;
    b->empty_ms=b->empty_streak=0;
    b->sample[b->count++]=s;
    if(b->cancel_request)b->state=X_backend_CANCELLED;
    else if(!b->title && b->count==b->limit)b->state=X_backend_DONE;
    return 1;
}
void x_backend_request_cancel(X_backend_Burst *b){
    if(b->state==X_backend_ARMED)b->state=X_backend_CANCELLED;
    else if(b->state==X_backend_RUNNING)b->cancel_request=1;
}
void x_backend_cancel(X_backend_Burst *b){
    if(b->state==X_backend_RUNNING || b->state==X_backend_ARMED)b->state=X_backend_CANCELLED;
}
uint32_t x_backend_mean_work(const X_backend_Burst *b){
    uint32_t i;uint64_t t=0;if(!b->count)return 0;
    for(i=0;i<b->count;++i)t+=b->sample[i].work_ms;
    return (uint32_t)(t/b->count);
}
uint32_t x_backend_mean_gp0_tenths(const X_backend_Burst *b){
    uint32_t i;uint64_t t=0;if(!b->count)return 0;
    for(i=0;i<b->count;++i)t+=b->sample[i].gp0_tenths;
    return (uint32_t)(t/b->count);
}
uint32_t x_backend_mean_fps_x100(const X_backend_Burst *b){
    uint32_t i;uint64_t t=0;if(!b->count)return 0;
    for(i=0;i<b->count;++i)t+=b->sample[i].fps_x100;
    return (uint32_t)(t/b->count);
}
