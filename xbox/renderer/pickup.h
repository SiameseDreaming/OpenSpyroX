#pragma once
#include <stdint.h>
typedef struct {unsigned actor,model,begin,end,first,count;} Pickup_pause;
typedef struct {unsigned xy;float x,y,z;int16_t local[3];} Corner_pause;
typedef struct {unsigned used,n,level;Pickup_pause item[64];Corner_pause point[1024];} Bank_pause;
extern Bank_pause pickup_pause[2];
extern unsigned bank_pause;
static inline unsigned pickupTag_pause(unsigned src){
    Bank_pause *b=pickup_pause+bank_pause;
    if(!b->used || src<b->item[0].begin || src>=b->item[b->used-1].end)return 0;
    unsigned i=0,j=b->used;
    while(i<j){
        unsigned k=(i+j)/2;
        if(src<b->item[k].begin)j=k;
        else if(src>=b->item[k].end)i=k+1;
        else return 8192+k;
    }
    return 0;
}
