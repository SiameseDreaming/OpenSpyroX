#include "platform_ft3.h"
/* Small independent log, one entry per captured frame. The full profiling
 * arrays are reused in blocks of 600 without resetting guest or GPU state. */
typedef struct {
    uint32_t yield,ms,mode,step,pressed,held,polls,starts,edges,free_pages,packets,holds,menu,selection,choice,port0,port1;
    uint32_t vertices,patches,height,missing,invalid,overflow,alloc,unsupported,skyline,fades,fade_rgb;
    uint32_t worker,gp0,io,transfer,atlas,decode,submit,replay;
    uint32_t queued,discarded,replayed,pending,fade_queue,fade_drop,fade_replay;
    uint32_t capacity,partial,unsafe,reads,transfers;
    /* Inclusive guest timers already populated by the Xbox_wait object. */
    uint32_t world,actors,spyro,sky,otag,rtps,rtpt,mvmva,nclip,capture,ft3,display_parks;
    uint32_t raw_pad,vblank_ticks,spyro_z,carries,prior_vbl,prior_finish,prior_ui;
    uint16_t motion_buttons,level;
    uint8_t game_state,spyro_state,substate,frame_step;
    uint16_t xbox_buttons;
    uint8_t latch_open,demo_mode;
    uint16_t culled,batches,probes;
    uint32_t layers,covered,clipped,in_span,out_span,clip_fallback;
    uint8_t widescreen;
    uint8_t wide_capture;
    uint16_t parked;
} TitleRow;
static TitleRow title_rows[X_live_HISTORY];
static uint32_t title_count;
typedef struct {uint32_t frames,ms,replay,slow,free_min,sky_us,atlas_us,packets,world_us,otag_us;} X_live_Level;
static X_live_Level level_live[256];
typedef struct {uint32_t frames,ms,worst,slow,free_min;} Session_live;
static Session_live session_levels_live[2][256],demo_play_live;
static void add_frame_live(Session_live *m,const TitleRow *row){
    if(!m->frames || row->free_pages<m->free_min)m->free_min=row->free_pages;
    if(row->ms>m->worst)m->worst=row->ms;
    ++m->frames;m->ms+=row->ms;m->slow+=row->ms>=50;
}
static void x_live_summarize(const TitleRow *row){
    if(!row->game_state && row->demo_mode==1 && row->level && row->level<256)
        add_frame_live(&demo_play_live,row);
    if(!row->game_state && !row->demo_mode && row->level<256){
        add_frame_live(&session_levels_live[!!row->widescreen][row->level],row);
        X_live_Level *l=&level_live[row->level];
        if(!l->frames || row->free_pages<l->free_min)l->free_min=row->free_pages;
        l->sky_us+=row->sky/733u;l->atlas_us+=row->atlas/733u;
        l->packets+=row->packets;
        l->world_us+=row->world/733u;l->otag_us+=row->otag/733u;
        ++l->frames;l->ms+=row->ms;l->replay+=row->replay;l->slow+=row->ms>50;
    }
}
static uint64_t title_replay_prev;
#include "platform_credits.h"
static Credits_live creditsLog_live;
static uint32_t additive_live,rescue_live;
static uint32_t title_word(uint32_t address){
    uint32_t value;
    memcpy(&value,xbox_memory_guest_checked(address,4),4);
    return value;
}
static void measure_live(const TitleRow *);
static void title_record(const X_backend_Sample *s,const X_health_Health *h){
    /* One sample requires at least one distinct worker park. */
    if(title_count>=X_live_ROW_LIMIT){
        x_backend_cancel(&x_backend_burst);
        return;
    }
    uint64_t replay=x_live.replay_cycles;
    uint64_t delta=replay-(title_count?title_replay_prev:0);
    title_replay_prev=replay;
    TitleRow *row=&title_rows[title_count%X_live_HISTORY];
    ++title_count;
    Xbox_gpu_GpuStats visibility=xbox_gpu_gpu_stats();
    opaque_live+=visibility.opaque_hits;
    packed_live+=visibility.alternate;
    *row=(TitleRow){s->yielded,s->wall_ms,
        title_word(0x80078d78u),title_word(0x80078d88u),
        title_word(0x80077378u),title_word(0x80077380u),
        title_pad.reports,title_pad.start_reports,title_pad.edges,h->available,s->packets,h->held,
        title_word(0x80078d7cu),title_word(0x80078d8cu),title_word(0x80078d90u),
        card_probe.calls[0],card_probe.calls[1],s->vertices,h->patches,h->height,s->gpu_missing_textures,
        h->invalid,h->overflow,h->alloc,h->unsupported,x_live_skyline,h->fades,xbox_gpu_gpu_stats().fade_rgb,
        s->work_ms,s->gp0_tenths,(uint32_t)(x_wrapped_profile_delta.cycles[X_wrapped_FILE_IO]*10/X_wrapped_CYCLES_PER_MS),
        (uint32_t)(x_wrapped_profile_delta.cycles[X_wrapped_VRAM_TRANSFER]*10/X_wrapped_CYCLES_PER_MS),
        h->atlas_cycles,h->decode_cycles,s->submit_ms,(uint32_t)(delta*10/X_wrapped_CYCLES_PER_MS),
        h->queued,h->discarded,h->replayed,h->pending,x_live.fades,x_live.fade_discard,x_live.fade_replay,
        x_live.capacity,x_live.partial,x_live.unsafe,x_live.reads,x_live.transfers,
        x_raster_live.cycles[0],x_raster_live.cycles[1],x_raster_live.cycles[2],x_raster_live.cycles[3],x_raster_live.cycles[4],
        x_gte_gte.cycles[0],x_gte_gte.cycles[1],x_gte_gte.cycles[2],x_gte_gte.cycles[3],
        (uint32_t)x_wrapped_profile_delta.cycles[X_wrapped_CAPTURE],x_live_ft3,x_live_swap.display_parks,
        title_word(0x800786a0u),title_word(0x800758c8u),
        title_word(0x80078a60u),x_live_swap.carries,
        x_wait_pending.vbl,x_wait_pending.finish,x_wait_pending.ui,(uint16_t)x_live_swap.motion_buttons,
        (uint16_t)title_word(0x8007596cu),(uint8_t)title_word(0x800757d8u),
        (uint8_t)title_word(0x80078ad0u),(uint8_t)title_word(0x80078ad4u),
        (uint8_t)title_word(0x800756ccu),
        (uint16_t)title_pad.buttons,(uint8_t)title_word(0x80075868u),
        (uint8_t)title_word(0x80075714u),
        visibility.culled,visibility.batches,visibility.probes,visibility.layers,visibility.covered,visibility.clipped,visibility.in_span,visibility.out_span,visibility.clip_fallback,active_wide_live,wide_capture_live,shot_live.n};
    if(row->game_state==12 && balloon_live(row->game_state,row->demo_mode,title_word(0x800777e8u))){
        ++dialogue_live.frames;dialogue_live.submissions+=submissions_motion;
        dialogue_live.ms+=row->ms;
        dialogue_live.worker+=row->worker;
        dialogue_live.slow+=row->ms>=50;
        if(row->ms>dialogue_live.peak)dialogue_live.peak=row->ms;
    }
    measure_live(row);
    audio_context_live(row->game_state,row->level,title_count);
    sample_live(row->game_state==14 && !row->demo_mode && title_word(0x8007566cu)==1,row->ms);
    x_live_summarize(row);
    if(row->game_state==15 && !row->demo_mode)
        note_credits_live(&creditsLog_live,title_word(0x800757acu),title_word(0x80075704u),row->io,row->ms);
    unsigned flashes=xbox_gpu_gpu_stats().additive;
    additive_live+=flashes;
    if(row->game_state==8)rescue_live+=flashes;

}
static unsigned title_write(const char *path){
    FILE *f=fopen(path,"wb");
    if(!f)return 2;
    int ok=fprintf(f,"frame,yield,wall_ms,title_mode,title_step,pressed,held,polls,start_reports,start_edges,free_pages,gpu_packets,holds,menu_state,selection,yes_no,card0_queries,card1_queries,vertices,atlas_patches,atlas_height,missing_textures,invalid,overflow,alloc_fail,unsupported,skyline,fade_quads,fade_rgb,worker_ms,gp0_tenths,file_tenths,transfer_tenths,atlas_cycles,decode_cycles,prior_submit_ms,replay_tenths,queued,discarded,replayed,pending,fade_queued,fade_discarded,fade_replayed,capacity,partial,unsafe,reads,transfers,world_cycles,actors_cycles,spyro_cycles,sky_cycles,otag_cycles,rtps_cycles,rtpt_cycles,mvmva_cycles,nclip_cycles,capture_cycles,ft3_total,display_parks,xbox_buttons,raw_pad,latch_open,demo_mode,vblank_ticks,game_state,level,spyro_state,substate,spyro_z,frame_step,carries,last_carry_buttons,prior_vbl_cycles,prior_finish_cycles,prior_ui_cycles,offscreen_textured,atlas_batches,coverage_probes,geometry_layers,covered_layers,clipped_packets,edge_in_px,edge_out_px,clip_fallback,widescreen,parked,wide_capture\n")>=0;
    /* UI-only export. A row has 89 decimal uint32 fields, at most
     * 979 bytes including separators and newline. Batch disk writes. */
    static char block[16384];
    size_t used=0;
    unsigned first=title_count>X_live_HISTORY?title_count-X_live_HISTORY:0;
    for(unsigned i=first;ok && i<title_count;i++){
        if(sizeof block-used<1024){
            if(fwrite(block,1,used,f)!=used){ok=0;break;}
            used=0;
        }
        const TitleRow *r=&title_rows[i%X_live_HISTORY];
        const uint32_t fields[]={
            i+1,r->yield,r->ms,r->mode,r->step,r->pressed,r->held,r->polls,
            r->starts,r->edges,r->free_pages,r->packets,r->holds,r->menu,r->selection,r->choice,r->port0,r->port1,
            r->vertices,r->patches,r->height,r->missing,r->invalid,r->overflow,r->alloc,r->unsupported,r->skyline,r->fades,r->fade_rgb,
            r->worker,r->gp0,r->io,r->transfer,r->atlas,r->decode,r->submit,r->replay,
            r->queued,r->discarded,r->replayed,r->pending,r->fade_queue,r->fade_drop,r->fade_replay,
            r->capacity,r->partial,r->unsafe,r->reads,r->transfers,
            r->world,r->actors,r->spyro,r->sky,r->otag,r->rtps,r->rtpt,r->mvmva,r->nclip,r->capture,r->ft3,r->display_parks,
            (unsigned)r->xbox_buttons,r->raw_pad,(unsigned)r->latch_open,(unsigned)r->demo_mode,r->vblank_ticks,
            (unsigned)r->game_state,(unsigned)r->level,(unsigned)r->spyro_state,(unsigned)r->substate,
            r->spyro_z,(unsigned)r->frame_step,r->carries,(unsigned)r->motion_buttons,
            r->prior_vbl,r->prior_finish,r->prior_ui,r->culled,r->batches,r->probes,r->layers,r->covered,r->clipped,r->in_span,r->out_span,r->clip_fallback,r->widescreen,r->parked,r->wide_capture};
        _Static_assert(sizeof fields/sizeof fields[0]==89,"TITLE CSV width");
        for(unsigned j=0;j<89;j++){
            uint32_t v=fields[j];
            char digits[10];unsigned n=0;
            do{digits[n++]=(char)('0'+v%10u);v/=10u;}while(v);
            while(n)block[used++]=digits[--n];
            block[used++]=j==88?'\n':',';
        }
    }
    if(ok && used)ok=fwrite(block,1,used,f)==used;
    return (fclose(f)==0 && ok)?1:3;
}
static void title_save(void){
    (void)nxMountDrive('E',"\\Device\\Harddisk0\\Partition1\\");
    x_backend_csv_status=title_write("E:\\OpenSpyro_TITLE.csv");
    if(frame_count_live){
        FILE *f=fopen("E:\\OpenSpyro_FRAME.csv","wb");
        if(!f)x_backend_csv_status=3;
        else{
            int ok=write_frames_live(f);
            if(fclose(f)!=0 || !ok)x_backend_csv_status=3;
        }
    }
}
