#pragma once
#include <stdint.h>
#include <string.h>
enum { CAP_live=8192, TARGET_live=4800 };
typedef struct {
    short data[CAP_live][2],last[2],played[2];
    unsigned restart;
    uint32_t head,tail,underruns,missing,callbacks,primed;
} Ring_live;
/* Single producer and consumer. Monotonic unsigned counters wrap together. */
static unsigned queued_live(Ring_live *r){
    return r->head-__atomic_load_n(&r->tail,__ATOMIC_ACQUIRE);
}
static int push_live(Ring_live *r,const short *src){
    if(queued_live(r)>CAP_live-800)return 0;
    /* Exact 147:160 ratio. Delay one input sample for interpolation
     * across block boundaries without extrapolation or phase drift. */
    unsigned head=r->head;
    /* The 160 phases repeat five times. Advance the source one pair
     * at each phase wrap, retaining signed truncation toward zero. */
    unsigned phase=0;
    const short *previous=r->last,*current=src;
    for(unsigned i=0;i<800;i++){
        short *out=r->data[(head+i)&(CAP_live-1)];
        for(unsigned c=0;c<2;c++){
            int p=previous[c];
            out[c]=(short)((p*160+(current[c]-p)*(int)phase)/160);
        }
        phase+=147;
        if(phase>=160){phase-=160;previous=current;current+=2;}
    }
    memcpy(r->last,src+1468,4);
    __atomic_store_n(&r->head,r->head+800,__ATOMIC_RELEASE);
    return 1;
}
#include "../input/consume.inc"
