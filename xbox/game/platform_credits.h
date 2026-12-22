#pragma once
#include <stdint.h>
#include <stdio.h>

/* The loader advances the index after installing a page. Indices 1..10
 * and 11..20 are the two scrolls. Reserve slot zero for other states.
 * Mode and I/O describe the parked sample, not its exact cause. */
enum { CREDIT_PAGES_live=21, CREDIT_KINDS_live=3 };
typedef struct {uint32_t frames,ms,worst,slow;} CreditTime_live;
typedef struct {CreditTime_live page[CREDIT_PAGES_live][CREDIT_KINDS_live];} Credits_live;
static inline void note_credits_live(Credits_live *log,unsigned page,unsigned mode,unsigned io,unsigned ms){
    unsigned kind=mode>4?2:io?1:0;
    CreditTime_live *t=&log->page[page<CREDIT_PAGES_live?page:0][kind];
    ++t->frames;t->ms+=ms;t->slow+=ms>=50;
    if(ms>t->worst)t->worst=ms;
}
static inline void write_credits_live(FILE *f,const Credits_live *log){
    for(unsigned i=0;i<CREDIT_PAGES_live;i++)for(unsigned k=0;k<CREDIT_KINDS_live;k++){
        const CreditTime_live *t=&log->page[i][k];
        if(t->frames)fprintf(f,"credits_page=%u kind=%u frames=%u wall_ms=%u worst_ms=%u ge50=%u\n",
                             i,k,t->frames,t->ms,t->worst,t->slow);
    }
}
