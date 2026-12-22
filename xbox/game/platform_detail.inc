/* The optional second route reuses the original tracks and native loader.
 * These rows have their own time base and do not enter the Xbox_bench comparison. */
enum { DETAIL_PAGES_live=10, DETAIL_COUNT_live=450, DETAIL_KEYS_live=DETAIL_PAGES_live*DETAIL_COUNT_live };
#include "platform_adaptive.h"
static Adaptive_live adaptive_live;
static void feedback_live(const TitleRow *r,unsigned mode){
    if(mode!=4 || r->game_state==1 || r->demo_mode){
        adaptive_live=(Adaptive_live){0};
        return;
    }
    if(!r->game_state && r->vertices && !r->missing && !r->overflow && !r->invalid && !r->alloc)
        observe_detail_live(&adaptive_live,r->level,r->ms,r->worker,r->atlas,r->decode,r->packets);
}
static unsigned detail_run_live,detail_count_live,detail_saved_live;
static const unsigned limits_live[]={0x8000u,0xc000u,0x10000u,0x18000u};
static unsigned current_page_live(void){
    return tour_live.index<TOUR_PAGES_live?page_id_live(tour_live.index):(tour_live.index&1?12u:10u);
}
static const TourPage_live *page_live(void){return tour_data_live.page+current_page_live();}
static unsigned extra_live(void){return tour_live.index>=TOUR_PAGES_live;}
static unsigned preset_live(void){
    if(!tour_enabled_live)return detail_choice_live;
    if(spectator_live && extra_live())return (tour_live.index-TOUR_PAGES_live)/2;
    /* Use the same detail for the main tour and its gameplay follow-up.
     * The state and demo checks in world_begin still apply. */
    return BENCH_MAX_live;
}
typedef struct {
    uint32_t bits[8],bytes;
    uint16_t near_count,far_count;
    int16_t zone;
    uint16_t mode;
} Visibility_live;
static Visibility_live view_live,submitted_view_live;
typedef struct {
    Visibility_live view;
    uint32_t frame,ms,worker,packets,vertices,atlas,decode;
    uint16_t free_pages,music,entities,batches,wide;
} DetailRow_live;
#include "../renderer/storage.inc"
static unsigned cursor_live;
/* Last requested world threshold for each kind of level draw. Count
 * actual SetupFrameOT calls, not the number of frames showing a snapshot. */
typedef struct {unsigned draws,depth,level;} DetailUse_live;
static DetailUse_live detail_use_live[4];
/* Called only around SetupFrameOT's world draw. No changes to the camera,
 * the far plane, the visibility zone, assets, or the guest's global setting. */
unsigned world_begin_live(unsigned zone){
    unsigned state=title_word(0x800757d8u),demo=title_word(0x80075714u);
    unsigned mode=preset_live();
    /* These calls render the current level. The pause/inventory menu
     * renders it once before converting the frame to a luma texture.
     * Keep the current adaptive threshold frozen for those draws. */
    unsigned view=state==0?0:(state==2 || state==3)?1:state==8?2:state==11?3:4;
    if(mode>4 || view>=4 || demo)mode=0;
#ifdef X_live_SUBPIXEL
    precision_begin_live((world_render(state) || state==11 || (state==12 && balloon_live(state,demo,title_word(0x800777e8u)))) && !demo?title_word(0x800757b0u):0);
#endif
    if(spectator_live && extra_live()){
        memset(&view_live,0,sizeof view_live);
        view_live.zone=(int16_t)zone;
        cursor_live=title_word(0x800757b0u);
    }
    unsigned level=title_word(0x8007596cu);
    unsigned depth=mode==4?depth_live(&adaptive_live,level):limits_live[mode];
    if(!demo && view<4){
        DetailUse_live *entry=detail_use_live+view;
        ++entry->draws;entry->depth=depth;entry->level=level;
    }
    return depth;
}
void world_end_live(unsigned depth){
#ifdef X_live_SUBPIXEL
    if(precision_live.collect)precision_finish_live(title_word(0x800757b0u));
#endif
    if(!spectator_live || !extra_live())return;
    const uint8_t *drawn=xbox_memory_guest_checked(0x800771c8u,256);
    for(unsigned i=0;i<256;++i)if(drawn[i])view_live.bits[i/32]|=1u<<(i&31);
    view_live.bytes=title_word(0x800757b0u)-cursor_live;
    view_live.mode=depth>>10;
}
/* Record list lengths before the renderer reuses the space for subdivision. */
const unsigned *world_lists_live(unsigned near_end,unsigned far_end){
    static unsigned words[128];
    const unsigned *tail=NULL;
    if(near_end>=0x80071af4u && near_end<0x80071cf4u && !(near_end&3u)){
        unsigned n=near_end-0x80071af4u;
        if(n)memcpy(words,xbox_memory_guest_checked(0x80071af4u,n),n);
        words[n/4]=0;
        tail=words;
    }
    if(!spectator_live || !extra_live())return tail;
    view_live.near_count=(near_end-0x800718f4u)/4;
    view_live.far_count=(far_end-0x80071cf4u)/4;
    return tail;
}
#ifndef DETAIL_PATH_live
#define DETAIL_PATH_live "E:\\OpenSpyro_DETAIL.csv"
#endif
void detail_save_live(void){
    if(!detail_run_live)return;
    FILE *f=fopen(DETAIL_PATH_live,"wb");
    if(!f)return;
    int ok=fputs("mode,level,key,track_hash,frame,wide,music,entities,wall_ms,worker_ms,packets,vertices,batches,atlas_us,decode_us,free_pages,depth,zone,near_list,far_list,world_bytes,camera_z,pitch,chunk_mask\n",f)>=0;
    for(unsigned i=0;ok && i<detail_count_live;++i){
        unsigned j=i/DETAIL_COUNT_live,key=i%DETAIL_COUNT_live;
        const TourPage_live *page=&tour_data_live.page[(j&1)?12:10];
        const TourKey_live *pose=&tour_data_live.key[page->first+key];
        const DetailRow_live *r=detail_rows_live+i;
        const Visibility_live *v=&r->view;
        ok=fprintf(f,"%u,%u,%u,%08x,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%u,%u,%u,%d,%d,",
            j/2,page->level,key,page->hash,r->frame,r->wide,r->music,r->entities,r->ms,r->worker,r->packets,
            r->vertices,r->batches,r->atlas,r->decode,r->free_pages,v->mode<<10,v->zone,v->near_count,
            v->far_count,v->bytes,pose->xyz[2],((pose->angles[1]+2048)&4095)-2048)>=0;
        char mask[65];
        for(unsigned n=0;n<64;n++)mask[63-n]="0123456789abcdef"[(v->bits[n/8]>>(4*(n%8)))&15];
        mask[64]='\n';
        if(ok)ok=fwrite(mask,1,sizeof mask,f)==sizeof mask;
    }
    detail_saved_live=fclose(f)==0 && ok;
}
