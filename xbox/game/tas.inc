#include "../stonehill/runner.h"
void xboxPoll_replay(void){
    if(!enabled_replay || error_replay || done_replay)return;
    unsigned char *raw=xbox_memory_guest_checked(0x800786a0,8);
    const unsigned char *open=xbox_memory_guest_checked(0x80075868,1);
    poll_replay(raw,*open);
}
static void apply_replay(const unsigned *p){
    memcpy(xbox_memory_guest_checked(0x80077378u,32),p,32);
    memcpy(xbox_memory_guest_checked(0x800773bcu,48),p+8,48);
}
/* All output is deferred until the worker has stopped. Time the load and
 * camera separately from gameplay, without driving inputs from wall time. */
typedef struct {
    unsigned start,elapsed,checks,waits,waitStart,waitMs,parks,peak,sum,gpuErrors;
    unsigned level,state,x,y,z,gems,home,stone,move,keys,rawTicks,expected,actual;
} Measure_route;
static Measure_route results_route[phases_route+1];
static unsigned current_route,started_route;
static void step_replay(void){
    if(done_replay || error_replay)return;
    if(save_enabled_live || commits_live){error_replay=11;return;}
    unsigned before=test_route.phase,now=GetTickCount(),state=title_word(0x800757d8);
    if(!started_route && state==GS_GAMEPLAY){started_route=1;results_route[0].start=now;}
    step_route(title_word,digital_live,apply_replay);
    if(!started_route)return;
    unsigned phase=before?test_route.phase:0;
    if(phase!=current_route){
        Measure_route *prev=&results_route[current_route];
        prev->elapsed=now-prev->start;
        if(prev->waits)prev->waitMs=now-prev->waitStart;
        current_route=phase;
        results_route[phase].start=now;
    }
    Measure_route *m=&results_route[phase];
    m->elapsed=now-m->start;
    if(phase && test_route.wait){
        if(!m->waits)m->waitStart=now;
        ++m->waits;
        m->waitMs=now-m->waitStart;
    }
    m->checks=phase?test_route.age:matched_replay;
    m->level=title_word(0x8007596c);m->state=state;
    m->x=title_word(0x80078a58);m->y=title_word(0x80078a5c);m->z=title_word(0x80078a60);
    m->gems=title_word(0x80075860);m->home=title_word(0x80077420);m->stone=title_word(0x80077424);
    m->move=title_word(0x80078ad0);m->keys=title_word(0x80077380)&65535;
    m->rawTicks=title_word(0x80075760);m->expected=expected_replay;m->actual=actual_replay;
}
static void park_replay(unsigned us){
    if(!started_route)return;
    Measure_route *m=&results_route[current_route];
    Xbox_gpu_GpuStats g=xbox_gpu_gpu_stats();
    if(g.invalid || g.overflow || g.alloc_fail)m->gpuErrors++;
    if(title_word(0x800757d8)!=GS_GAMEPLAY)return;
    ++m->parks;
    m->sum+=us;
    if(us>m->peak)m->peak=us;
}
static int save_replay(void){
#ifdef ROUTE_routeB
    FILE *f=fopen("D:\\TAS.csv","wb");
#else
    FILE *f=fopen("D:\\TAS.csv","wb");
#endif
    if(!f)return 0;
    int ok=fputs("run,phase,route_level,matched,required,elapsed_ms,transition_updates,transition_ms,parks,avg_worker_us,peak_worker_us,gpu_errors,level,state,x,y,z,move,held,raw_ticks,gems,artisans,stone,expected,actual,cursor,rescue_updates,commits,underruns,done,error\n",f)>=0;
    for(unsigned i=0;ok && i<=current_route;i++){
        const Measure_route *m=&results_route[i];
        ok=fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            runId_run,i,i?segments_route[i-1].level:10,m->checks,i?segments_route[i-1].duration:count_replay,
            m->elapsed,m->waits,m->waitMs,m->parks,m->parks?m->sum/m->parks:0,m->peak,m->gpuErrors,
            m->level,m->state,m->x,m->y,m->z,m->move,m->keys,m->rawTicks,m->gems,m->home,m->stone,
            m->expected,m->actual,frame_replay,wait_replay,commits_live,ring_live.underruns,done_replay,error_replay)>0;
    }
    return fclose(f)==0 && ok;
}
