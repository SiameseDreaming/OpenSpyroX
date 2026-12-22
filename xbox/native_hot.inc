/* Worker-owned between resumes. The UI aggregates only parked intervals.
 * Accumulating exclusive cycles makes the difference since entry exactly
 * the time charged to nested measured calls, including recursion. */
#include "native_hot.h"
#ifndef CLOCK_live
#define CLOCK_live xbox_timing_read_tsc
#endif
#define HOT_live(name) #name,
static const char *const names_live[]={
#include "native_ids.inc"
    "MixBlock","AudioPump"
};
#undef HOT_live
typedef struct {uint64_t total,self,peak;unsigned calls,frames;} Stat_live;
typedef struct {unsigned n,wall,worker,packets,vertices;} Totals_live;
typedef struct {
    Stat_live fn[H_live_Count];
    Totals_live sampled,paired[2];
    unsigned rejected;
} Group_live;
static const char *const groups_live[]={"movement","rescue","idle_window","gameplay"};
static Group_live groups_data_live[4];
static Stat_live current_live[H_live_Count];
volatile unsigned profile_live;
static unsigned gen_live,group_live,hot_level_live,mode_live,oldframe_live,oldgroup_live,oldlevel_live,oldmode_live,oldstep_live;
static uint64_t charged_live;
static Totals_live old_live;
static unsigned invalid_live,crossed_live;
void begin_live(Scope_live *s,unsigned id){
    s->id=id;s->generation=gen_live;s->children=charged_live;s->start=CLOCK_live();
}
void end_live(const Scope_live *s){
    if(s->generation!=gen_live){++crossed_live;return;}
    uint64_t dt=CLOCK_live()-s->start,child=charged_live-s->children;
    if(child>dt || dt>UINT64_C(3665000000)){++invalid_live;return;}
    Stat_live *v=&current_live[s->id];
    ++v->calls;v->total+=dt;v->self+=dt-child;
    if(dt>v->peak)v->peak=dt;
    charged_live+=dt-child;
}
static void arm_hot_live(unsigned frame,unsigned group,unsigned level,unsigned eligible){
    /* Each pair is followed by thirty unmeasured frames. Reverse order on
     * alternate pairs. Avoid the existing 1-in-64 detailed profile. */
    if(!++gen_live)++gen_live;
    profile_live=mode_live=0;
    unsigned k=frame&31;
    if(!eligible || group>=4 || (k!=3 && k!=4))return;
    mode_live=1+((k==3)^!!(frame&32));group_live=group;hot_level_live=level;
    if(mode_live==2){
        charged_live=0;
        memset(current_live,0,sizeof current_live);
        profile_live=1;
    }
}
static void sum_hot_live(Totals_live *dst,Totals_live a){
    ++dst->n;dst->wall+=a.wall;dst->worker+=a.worker;
    dst->packets+=a.packets;dst->vertices+=a.vertices;
}
static int near_live(unsigned a,unsigned b){
    return a && b && (uint64_t)(a>b?a-b:b-a)*50<=(a<b?a:b);
}
static void finish_hot_live(const TitleRow *r,unsigned frame){
    profile_live=0;
    if(!mode_live || r->demo_mode || r->level!=hot_level_live ||
       r->game_state!=(group_live==1?8:0) || r->invalid || r->alloc || r->overflow ||
       r->missing || !r->packets || !r->vertices || !r->ms){oldmode_live=0;return;}
    Group_live *g=&groups_data_live[group_live];
    Totals_live t={1,r->ms,r->worker,r->packets,r->vertices};
    if(mode_live==2){
        sum_hot_live(&g->sampled,t);
        for(unsigned i=0;i<H_live_Count;i++){
            Stat_live *v=current_live+i,*d=g->fn+i;
            if(!v->calls)continue;
            d->calls+=v->calls;d->total+=v->total;d->self+=v->self;++d->frames;
            if(v->peak>d->peak)d->peak=v->peak;
        }
    }
    if((frame&31)==5){
        if(oldmode_live && oldmode_live!=mode_live && oldframe_live+1==frame &&
           oldgroup_live==group_live && oldlevel_live==hot_level_live && oldstep_live==r->frame_step &&
           near_live(old_live.packets,t.packets) && near_live(old_live.vertices,t.vertices)){
            sum_hot_live(&g->paired[mode_live-1],t);
            sum_hot_live(&g->paired[oldmode_live-1],old_live);
        }else ++g->rejected;
    }
    oldmode_live=mode_live;oldframe_live=frame;oldlevel_live=hot_level_live;oldgroup_live=group_live;
    oldstep_live=r->frame_step;old_live=t;
}
static unsigned hot_write_live(FILE *f){
    fprintf(f,"phase,rank,routine,sample_frames,active_frames,calls,self_us,inclusive_us,max_call_us,self_us_per_frame,wall_ms,worker_ms,packets,vertices\n");
    for(unsigned j=0;j<4;j++){
        Group_live *g=groups_data_live+j;
        Totals_live t=g->sampled;
        unsigned char used[H_live_Count]={0};
        for(unsigned k=1;k<=H_live_Count;k++){
            unsigned best=H_live_Count;
            for(unsigned i=0;i<H_live_Count;i++)if(!used[i] && g->fn[i].calls &&
               (best==H_live_Count || g->fn[i].self>g->fn[best].self))best=i;
            if(best==H_live_Count)break;
            used[best]=1;
            Stat_live v=g->fn[best];
            fprintf(f,"%s,%u,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
                groups_live[j],k,names_live[best],t.n,v.frames,v.calls,(unsigned)(v.self/733),
                (unsigned)(v.total/733),(unsigned)(v.peak/733),(unsigned)(v.self/733/t.n),
                t.wall,t.worker,t.packets,t.vertices);
        }
    }
    return !ferror(f);
}
/* After the worker stops, time identical empty calls with and without
 * profiling. Keep the best batch of each to reduce interrupt noise.
 * This estimates the cost of the hooks only, not code layout effects. */
static __attribute__((noinline)) void empty_hot_live(void){
    TIME_live(AudioPump);
    __asm__ __volatile__("" ::: "memory");
}
static void calibrate_live(FILE *log){
    uint64_t best[2]={UINT64_MAX,UINT64_MAX};
    unsigned prior=profile_live;
    uint64_t saved=charged_live;
    Stat_live save=current_live[H_live_AudioPump];
    for(unsigned batch=0;batch<10;batch++){
        unsigned on=batch&1;
        profile_live=on;
        uint64_t start=CLOCK_live();
        for(unsigned i=0;i<2048;i++)empty_hot_live();
        uint64_t elapsed=CLOCK_live()-start;
        if(elapsed<best[on])best[on]=elapsed;
    }
    current_live[H_live_AudioPump]=save;
    charged_live=saved;
    profile_live=prior;
    fprintf(log,"hot_empty_calls=2048 disabled_cycles=%u enabled_cycles=%u\n",
            (unsigned)best[0],(unsigned)best[1]);
}
static unsigned hot_saved_audio;
static void hot_report_live(FILE *log,const char *path){
    calibrate_live(log);
    FILE *f=fopen(path,"wb");
    unsigned ok=0;
    if(f){ok=hot_write_live(f);if(fclose(f))ok=0;}
    hot_saved_audio=ok;
    fprintf(log,"hot_csv=%u crossed=%u invalid_clock=%u\n",ok,crossed_live,invalid_live);
    for(unsigned j=0;j<4;j++){
        Group_live *g=groups_data_live+j;
        if(!g->sampled.n)continue;
        Totals_live c=g->paired[0],p=g->paired[1];
        fprintf(log,"hot_phase=%s samples=%u pairs=%u rejected=%u control_wall_ms=%u timed_wall_ms=%u control_worker_ms=%u timed_worker_ms=%u control_packets=%u timed_packets=%u control_vertices=%u timed_vertices=%u\n",
            groups_live[j],g->sampled.n,c.n,g->rejected,c.wall,p.wall,c.worker,p.worker,
            c.packets,p.packets,c.vertices,p.vertices);
    }
}
