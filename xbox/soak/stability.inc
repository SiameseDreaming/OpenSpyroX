/* One opt-in campaign per process. Sample only at parked worker boundaries. */
extern unsigned failed_soak,retried_soak;
typedef struct {unsigned samples,first,last,low,lowTick;} Memory_soak;
static Memory_soak memory_soak[35];
static unsigned errors_soak,start_soak;
static void sampleMemory_soak(const Campaign_campaign *p){
    static unsigned tick,level,state,begun;
    if(p->late || !p->ticks)return;
    if(!begun){start_soak=GetTickCount();begun=1;}
    if(tick==p->ticks || (tick && level==p->level && state==p->state &&
       p->ticks-tick<60 && !p->done && !p->error))return;
    level=p->level;state=p->state;tick=p->ticks;
    if(level<10 || level>64 || level%10>5)return;
    Memory_soak *r=&memory_soak[(level/10-1)*6+level%10];
    MM_STATISTICS m={0};
    m.Length=sizeof m;
    if(MmQueryStatistics(&m)){errors_soak++;return;}
    r->last=m.AvailablePages*4;
    if(!r->samples)r->first=r->last;
    if(!r->samples || r->last<r->low){r->low=r->last;r->lowTick=tick;}
    r->samples++;
}
static int writeMemory_soak(FILE *f){
    if(fprintf(f,"timeouts=%u retries=%u memory_errors=%u elapsed_ms=%u\n",
        failed_soak,retried_soak,errors_soak,(unsigned)(GetTickCount()-start_soak))<=0)return 0;
    for(unsigned i=0;i<35;i++){
        Memory_soak *r=memory_soak+i;
        if(fprintf(f,"level=%u samples=%u first_kb=%u last_kb=%u low_kb=%u low_tick=%u\n",
            (unsigned)destination_live(i),r->samples,r->first,r->last,r->low,r->lowTick)<=0)return 0;
    }
    return 1;
}
