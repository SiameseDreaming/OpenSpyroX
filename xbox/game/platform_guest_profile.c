#include "platform_guest_profile.h"
#include <string.h>
/* Called on the guest worker only.  No locks, allocation, guest reads or IO. */
static X_checked_Profile x_checked;
static uint32_t x_checked_sample_due;
static int x_checked_enabled;
void xbox_checked_guest_reset(void){memset(&x_checked,0,sizeof(x_checked));x_checked_sample_due=0;x_checked_enabled=0;}
void xbox_checked_guest_enable(int enabled){x_checked_enabled=(enabled!=0);}
void xbox_checked_guest_tick(void){
    if(!x_checked_enabled){x_checked_sample_due=0;return;}
    ++x_checked.total_checked_calls;
    x_checked_sample_due=((x_checked.total_checked_calls & X_checked_SAMPLING_MASK)==0u);
}
int xbox_checked_guest_should_sample(void){return x_checked_sample_due!=0;}
void xbox_checked_guest_record(uint32_t pc,uint64_t cycles){
    uint32_t i,slot;
    ++x_checked.samples;
    slot=((pc>>2u)*2654435761u)&(X_checked_SLOTS-1u);
    for(i=0;i<X_checked_SLOTS;++i){
        X_checked_Entry *e=&x_checked.entries[(slot+i)&(X_checked_SLOTS-1u)];
        if(e->samples==0u){e->pc=pc;}
        if(e->samples==0u || e->pc==pc){
            ++e->samples;e->wrapper_cycles+=cycles;
            return;
        }
    }
    ++x_checked.collisions;
}
const X_checked_Profile *xbox_checked_guest_snapshot(void){return &x_checked;}
