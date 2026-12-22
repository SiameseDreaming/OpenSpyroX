#include "platform_tour.h"
unsigned tour_enabled_live,spectator_live;
static struct {
    unsigned index,started,warm,issued,pending,samples,wait,done,error,saved,wall,entities,submitted;
} tour_live;
typedef struct {
    uint32_t frame,ms,worker,packets,vertices,atlas,decode;
    uint16_t free_pages,hidden_triangles;
    uint16_t batches,music,entities;
    uint8_t wide;
    unsigned waits,cycles,retired,lookups,hits;
} TourRow_live;
#ifdef X_live_ATLAS_COST
typedef struct { unsigned frame,find,place,refresh,mode,texels,patches,reused; } SlowAtlas_live;
static SlowAtlas_live slow_atlas_live[64];
static unsigned slow_count_live;
extern unsigned refill_texels_audio,refill_patches_audio;
extern unsigned discovery_us_live,placement_us_live,refresh_us_live,placement_mode_live;
#endif
#include "../bench/rows.h"
/* A process launches either the stock camera tour or the lab. */
static union { TourRow_live tour[TOUR_KEYS_live]; LabRow lab[TOTAL]; } bench_bench;
#define route_rows_live bench_bench.tour
#define lab_rows bench_bench.lab
static unsigned tour_hidden_live;

/* Keep the original page IDs, camera indices, warm-up and random seeds.
 * Only the output array is compacted for the four-page route. */
static unsigned short_live;
static const unsigned quick_pages_live[]={0,12,15,18};
enum { SHORT_PAGES_live=sizeof quick_pages_live/sizeof *quick_pages_live, SHORT_KEYS_live=SHORT_PAGES_live*450 };
static unsigned tour_goal_live(void){return short_live?SHORT_KEYS_live:TOUR_KEYS_live;}
static unsigned pages_live(void){return short_live?SHORT_PAGES_live:TOUR_PAGES_live;}
static unsigned page_id_live(unsigned slot){
    return short_live && slot<SHORT_PAGES_live?quick_pages_live[slot]:slot;
}
#include "../renderer/path.inc"
#include "platform_detail.inc"
static unsigned row_start_live(const TourPage_live *p){
    return short_live?tour_live.index*450u:p->first;
}
#include "platform_visual.inc"
void tour_fail_live(unsigned code){
    if(!tour_live.error)tour_live.error=code;
    spectator_live=0;
}
void tour_pose_live(void){
    if(suite_tour.stage==SCAN_tour){camera_tour();return;}
    const TourPage_live *p=page_live();
    const TourKey_live *k=&tour_data_live.key[p->first+(tour_live.issued<p->count?tour_live.issued:p->count-1)];
    uint16_t angles[3];
    for(unsigned a=0;a<3;++a)angles[a]=(uint16_t)k->angles[a];
    memcpy(xbox_memory_guest_checked(0x80076df8u,12),k->xyz,12);
    memcpy(xbox_memory_guest_checked(0x80076e1cu,6),angles,6);
}
/* These zero-terminated queues are valid between BuildRenderEntityLists
 * and ComposeFrameScene. Count render candidates without following any
 * actor pointers. The next update can begin before the current UI sample. */
static unsigned list_length_live(unsigned address,unsigned limit){
    const uint8_t *start=xbox_memory_guest_checked(address,4u*limit);
    for(unsigned i=0;i<limit;i++){
        uint32_t entry;
        memcpy(&entry,start+4u*i,4);
        if(!entry)return i;
    }
    return limit;
}
void tour_entities_live(void){
    visual_entities_live();
    tour_live.entities=list_length_live(0x8006fcf4u,0x2200/4)+list_length_live(0x80071ef4u,0x200/4);
}
/* Worker owns the next pose. The host acknowledges the previous submission
 * only while parked. Drain the final pose before asking the normal loader
 * to change levels, even when there are multiple parks for one image. */
unsigned tour_before_live(void){
    spectator_live=0;
    if(tour_live.done || tour_live.error)return 0;
    if(title_word(0x800757d8u)!=0 || (int32_t)title_word(0x80075864u)>=0){
        if(tour_live.started || ++tour_live.wait>1800)tour_fail_live(1);
        return 0;
    }
    if(!tour_data_live.ready){tour_fail_live(2);return 0;}
    if(short_live && (detail_run_live || tour_live.index>=pages_live())){tour_fail_live(5);return 0;}
    const TourPage_live *p=page_live();
    if(title_word(0x8007596cu)!=p->level){tour_fail_live(4);return 0;}
    if(!tour_live.started){
        if(!p->count || (short_live && p->count!=450) || p->first>=TOUR_KEYS_live || p->count>TOUR_KEYS_live-p->first ||
           (extra_live()?(p->count!=DETAIL_COUNT_live || detail_count_live!=(tour_live.index-TOUR_PAGES_live)*DETAIL_COUNT_live):
            row_start_live(p)!=tour_live.samples)){
            tour_fail_live(5);return 0;
        }
        tour_live.started=1;
        tour_live.wait=0;
        put_live(0x80075ac0u,0x51c0ffeeu+current_page_live());
    }
    if(tour_live.issued==p->count && !tour_live.pending){
        if((!extra_live() && tour_live.samples!=row_start_live(p)+p->count) ||
           tour_live.index+1>=pages_live()+(detail_run_live?DETAIL_PAGES_live:0)){
            tour_fail_live(6);return 0;
        }
        tour_live.started=tour_live.warm=tour_live.issued=tour_live.wait=0;
        put_live(0x80075814u,0);
        ++tour_live.index;
        return page_live()->level;
    }
    if(++tour_live.wait>p->count+TOUR_WARM_live+120){tour_fail_live(7);return 0;}
    put_live(0x800756ccu,2);
    put_live(0x80075814u,1);
    put_live(0x80075918u,0);
    if(p->level==45 || p->level==55)put_live(0x80075840u,3600);
    spectator_live=1;
    visual_begin_live();
    tour_pose_live();
    return 0;
}
void tour_drawn_live(void){
    if(suite_tour.stage==SCAN_tour){drawn_tour();return;}
    hub_probe_live=vertex_probe_live=0;
    if(tour_live.error || tour_live.done)return;
    if(title_word(0x800757d8u)!=0 || tour_live.pending){tour_fail_live(8);return;}
    if(tour_live.warm<TOUR_WARM_live){++tour_live.warm;return;}
    const TourPage_live *p=page_live();
    if(tour_live.issued<p->count){
        tour_live.submitted=tour_live.entities;
        if(extra_live())submitted_view_live=view_live;
        tour_live.pending=row_start_live(p)+ ++tour_live.issued;
    }
}
static void tour_sample_live(const TitleRow *r,unsigned frame){
    if(!tour_live.pending || tour_live.error)return;
    const TourPage_live *p=page_live();
    if((!extra_live() && (tour_live.pending!=tour_live.samples+1 || tour_live.samples>=tour_goal_live())) ||
       r->level!=p->level || r->game_state || r->demo_mode || !r->vertices ||
       r->missing || r->overflow || r->invalid || r->alloc){
        tour_fail_live(9);return;
    }
    if(extra_live()){
        if(detail_count_live>=DETAIL_KEYS_live || tour_live.pending!=p->first+detail_count_live%DETAIL_COUNT_live+1 ||
           !submitted_view_live.mode){tour_fail_live(21);return;}
        detail_rows_live[detail_count_live++]=(DetailRow_live){submitted_view_live,frame,r->ms,r->worker,r->packets,r->vertices,
            r->atlas/733u,r->decode/733u,r->free_pages,(uint16_t)title_word(0x800774b0u),tour_live.submitted,r->batches,r->widescreen};
        tour_live.pending=0;
        feedback_live(r,(tour_live.index-TOUR_PAGES_live)/2);
        if(detail_count_live==DETAIL_KEYS_live)tour_live.done=1;
        return;
    }
    if(r->free_pages>65535 || tour_hidden_live%3 || tour_hidden_live/3>65535){tour_fail_live(22);return;}
#ifdef X_live_ATLAS_COST
    if(!tour_live.samples)slow_count_live=0;
    if(r->batches==1 && r->atlas>=7500u*733u && slow_count_live<64)
        slow_atlas_live[slow_count_live++]=(SlowAtlas_live){frame,discovery_us_live,placement_us_live,refresh_us_live,placement_mode_live,refill_texels_audio,refill_patches_audio,x_live_saved};
#endif
    route_rows_live[tour_live.samples++]=(TourRow_live){
        frame,r->ms,r->worker,r->packets,r->vertices,r->atlas/733u,r->decode/733u,
        r->free_pages,tour_hidden_live/3,r->batches,(uint16_t)title_word(0x800774b0u),tour_live.submitted,r->widescreen,
        x_live_waits,wait_cycles_wait,retired_wait,lookups_wait,motion_stats_motion.cache_hits
    };
    tour_live.wall+=r->ms;
    tour_live.pending=0;
    if(!detail_run_live && tour_live.samples==tour_goal_live())tour_live.done=1;
}
#ifndef TOUR_PATH_live
#define TOUR_PATH_live "E:\\OpenSpyro_TOUR.csv"
#endif
static void tour_save_live(void){
    if(!tour_enabled_live || detail_run_live==2)return;
    FILE *f=fopen(TOUR_PATH_live,"wb");
    if(!f)return;
    int ok=fputs("page,level,key,track_hash,frame,wide,music,entities,wall_ms,worker_ms,packets,vertices,batches,atlas_us,decode_us,free_pages,hidden_vertices,preset,total_waits,total_wait_cycles,total_retired,total_lookups,total_hits\n",f)>=0;
    char buf[4096];
    unsigned used=0;
    for(unsigned slot=0;ok && slot<pages_live();++slot){
        unsigned j=page_id_live(slot);
        const TourPage_live *p=&tour_data_live.page[j];
        unsigned first=short_live?slot*450u:p->first;
        for(unsigned k=0;ok && k<p->count && first+k<tour_live.samples;++k){
            const TourRow_live *r=route_rows_live+first+k;
            int n=snprintf(buf+used,sizeof buf-used,"%u,%u,%u,%08x,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
                j+1,p->level,k,p->hash,r->frame,r->wide,r->music,r->entities,r->ms,r->worker,r->packets,
                r->vertices,r->batches,r->atlas,r->decode,r->free_pages,3u*r->hidden_triangles,(unsigned)BENCH_MAX_live,
                r->waits,r->cycles,r->retired,r->lookups,r->hits);
            if(n<0 || (unsigned)n>=sizeof buf-used){ok=0;break;}
            used+=(unsigned)n;
            if(used>sizeof buf-288){ok=fwrite(buf,1,used,f)==used;used=0;}
        }
    }
    if(used && fwrite(buf,1,used,f)!=used)ok=0;
    tour_live.saved=fclose(f)==0 && ok;
}
