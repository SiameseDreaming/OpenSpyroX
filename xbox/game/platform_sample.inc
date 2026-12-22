#include "interpolate.h"
#include <stdlib.h>
/* Only the short X route. Keep timing keyed by camera index because a
 * draw's geometry is built before VSync, then submitted at a later park. */
static unsigned probes_probes;
typedef struct {unsigned cycles[9],status;} MidRow_stats;
static MidRow_stats mid_rows_stats[SHORT_KEYS_live];
static uint8_t *backup_stats;
static unsigned allocation_tried_stats;
uint64_t timer_stats(void){
#ifdef MID_stats_NATIVE
    static uint64_t tick;
    return ++tick;
#else
    return xbox_timing_read_tsc();
#endif
}
uint8_t *begin_mid_stats(TourKey_live *camera,unsigned **cost){
    *cost=NULL;
    if(!short_live || !tour_enabled_live || !tour_data_live.ready || !spectator_live ||
       !tour_live.started || tour_live.error || tour_live.done || tour_live.index>=SHORT_PAGES_live ||
       tour_live.warm<TOUR_WARM_live || detail_run_live || tour_live.issued>=450)return NULL;
    const TourPage_live *p=page_live();
    unsigned key=tour_live.issued;
    if(p->count!=450 || p->first>TOUR_KEYS_live-450 || title_word(0x800757d8u) ||
       title_word(0x80075714u) || title_word(0x8007596cu)!=p->level)return NULL;
    unsigned row=tour_live.index*450+key;
    MidRow_stats *r=&mid_rows_stats[row];
    *cost=r->cycles;
    if(!probes_probes)return NULL;
    if(row==SHORT_KEYS_live-1){free(backup_stats);backup_stats=NULL;}
    if(key%45!=22)return NULL;

    const TourKey_live *b=&tour_data_live.key[p->first+key];
    if(!midpoint_stats(b-2,b-1,b,camera)){r->status=2;return NULL;}
    if(!allocation_tried_stats){
        allocation_tried_stats=1;
        backup_stats=malloc(0x280400u);
    }
    r->status=backup_stats?1:3;
    return backup_stats;
}
#ifndef MID_stats_NATIVE
static unsigned mid_saved_stats,mid_complete_audio;
static void save_mid_stats(void){
    if(!short_live || !tour_enabled_live)return;
    FILE *f=fopen("E:\\OpenSpyro_MID.csv","wb");
    if(!f)return;
    int ok=fputs("page,level,key,frame,wall_ms,vertices,status,base_cycles,save_cycles,mid_cycles,restore_cycles,ot_cycles,dispatch_cycles,actors_cycles,terrain_cycles,sky_cycles\n",f)>=0;
    mid_complete_audio=tour_live.samples==SHORT_KEYS_live;
    char buf[4096];unsigned used=0;
    for(unsigned i=0;ok && i<tour_live.samples && i<SHORT_KEYS_live;i++){
        unsigned page=page_id_live(i/450);
        const MidRow_stats *m=&mid_rows_stats[i];
        if(!m->cycles[0] || !m->cycles[4] || !m->cycles[5] || m->cycles[5]>m->cycles[4] || !m->cycles[6] || !m->cycles[7] || !m->cycles[8] ||
           (uint64_t)m->cycles[6]+m->cycles[7]+m->cycles[8]>m->cycles[0] || (probes_probes && i%45==22 && (m->status!=1 ||
           !m->cycles[1] || !m->cycles[2] || !m->cycles[3])))mid_complete_audio=0;
        const TourRow_live *t=&route_rows_live[i];
        int n=snprintf(buf+used,sizeof buf-used,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            page+1,tour_data_live.page[page].level,i%450,t->frame,t->ms,t->vertices,
            m->status,m->cycles[0],m->cycles[1],m->cycles[2],m->cycles[3],m->cycles[4],m->cycles[5],m->cycles[6],m->cycles[7],m->cycles[8]);
        if(n<0 || (unsigned)n>=sizeof buf-used){ok=0;break;}
        used+=n;
        if(used>sizeof buf-208){ok=fwrite(buf,1,used,f)==used;used=0;}
    }
    if(ok && used)ok=fwrite(buf,1,used,f)==used;
    mid_saved_stats=fclose(f)==0 && ok;
}
#endif
