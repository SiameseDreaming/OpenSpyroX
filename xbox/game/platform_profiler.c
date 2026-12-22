#include "platform_profiler.h"
#include <string.h>
/* No heap allocations, no extra guest memory and no timing calls on UI thread. */
static Xbox_wrapped_Profile x_wrapped_running_totals;
void xbox_wrapped_profiler_reset(void){memset(&x_wrapped_running_totals,0,sizeof(x_wrapped_running_totals));}
void xbox_wrapped_profiler_add(unsigned category, uint64_t elapsed_cycles){
    if(category>=X_wrapped_CATEGORY_COUNT)return;
    x_wrapped_running_totals.cycles[category]+=elapsed_cycles;
    ++x_wrapped_running_totals.calls[category];
}
Xbox_wrapped_Profile xbox_wrapped_profiler_snapshot(void){return x_wrapped_running_totals;}
Xbox_wrapped_Profile xbox_wrapped_profiler_difference(Xbox_wrapped_Profile current, Xbox_wrapped_Profile previous){
    Xbox_wrapped_Profile out; unsigned i;
    for(i=0;i<X_wrapped_CATEGORY_COUNT;++i){
        out.cycles[i]=current.cycles[i]-previous.cycles[i];
        out.calls[i]=current.calls[i]-previous.calls[i];
    }
    return out;
}
Xbox_wrapped_Interval xbox_wrapped_profile_interval(uint32_t work_ms, uint32_t gp0_tenths,
                                      Xbox_wrapped_Profile delta){
    Xbox_wrapped_Interval r;uint64_t measured=gp0_tenths,work=(uint64_t)work_ms*10u;unsigned i;
    memset(&r,0,sizeof(r));
    for(i=0;i<X_wrapped_CATEGORY_COUNT;++i){
        uint64_t tenths=delta.cycles[i]*10u/X_wrapped_CYCLES_PER_MS;
        if(tenths>UINT32_MAX)tenths=UINT32_MAX;
        r.tenths[i]=(uint32_t)tenths;
        r.calls[i]=delta.calls[i];
        measured+=tenths;
    }
    if(measured<=work)r.unattributed_tenths=(uint32_t)(work-measured);
    else r.overbudget_tenths=(uint32_t)((measured-work)>UINT32_MAX?UINT32_MAX:(measured-work));
    return r;
}
