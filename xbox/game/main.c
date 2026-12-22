#define ROUTE_routeB 1
unsigned measure_measure;
unsigned detail_sky[12];
unsigned profile_profile,stages_profile[8],capture_profile,drain_profile;
#define LAB_RIGHT_PALETTES 1
/* Xbox host for open-spyro's REAL generated game data. This is a persistent
   porting foundation, not a PlayStation emulator or gameplay implementation.
   Full wasm2c execution and NV2A GPU backend are upcoming integration stages. */
#include <hal/video.h>
#include <hal/xbox.h>
#include <pbkit/pbkit.h>
#include <xboxkrnl/xboxkrnl.h>
#include <windows.h>
#include <SDL.h>
#include <string.h>
#include <stdint.h>
#include "psx_memory_xbox.h"
#include "memory_memory_adapter.h"
#include "../primitive_prim.h"
#include "../state_gpu_state.h"
#include "../packet_packet.h"
#include "../bridge_bridge.h"
#include "../triangle_triangle.h"
#include "../write_gpu.h"
#include "../render_gpu.h"
#include "../surface_gpu.h"
#include "../texture_gpu.h"
#include "../draw_gpu.h"
#include "../submit_gpu.h"
#include "../limits_limits.h"
#include "../queue_gpu.h"
#include <stdlib.h>
#include "../hold_hold.h"
#include "../timing_timing.h"
#include "../timing_gpu_profile.h"
#include "../imports_profile.h"
#include "platform_capture.h"
#include "platform_gpu.h"
#include "platform_texture.h"
#include "../backend_skip.h"
#include "platform_burst.h"
#include "platform_profiler.h"
#include "platform_guest_profile.h"
#include "../checked_memory_adapter.h"
#include "../range_range.h"
#include "../direct_direct.h"
#include "platform_boot.h"
#include "platform_bg.h"
#include "platform_f4.h"
static unsigned x_live_auto_launch,x_live_auto_park;
static X_math_Seek x_math_seek;
static uint32_t x_math_start_scalars;
#include "platform_burst.c"
#include "../worker_profile.c"
static X_worker_Row x_worker_rows[X_sample_CAP];
#include "vram_vram.h"
#include "../scan_raster.h"
#include "../gte_gte.h"
extern volatile uint32_t x_gte_fast;
extern uint32_t x_gte_scratch,x_gte_prim;
volatile uint32_t x_gte_profile,x105_fast;
#include "../raster_profile.h"
X_raster_Profile x_raster_live;
volatile uint32_t x_wait_fast;
uint32_t x_wait_scratch,x_wait_prim;
extern uint32_t x_wait_clear,x_wait_texels;
typedef struct {uint32_t scratch,prim,texels,clear,vbl,finish,ui,capture;} X_wait_Row;
static X_wait_Row x_wait_rows[X_sample_CAP],x_wait_pending;
static uint64_t x_wait_boundary;
#include "platform_ui.h"
static X_coop_UI x_draw_rows[X_sample_CAP],x_draw_pending;
uint32_t x105_hits;
uint32_t x_gte_depth;
X_gte_Gte x_gte_gte;
static uint64_t x_gte_begin;
typedef struct { X_gte_Gte g; uint32_t scratch,prim,raw,elapsed,hits,samples; X_raster_Profile runtime; } X_gte_Row;
static X_gte_Row x_gte_rows[X_sample_CAP];
static uint32_t x_scan_start_hash;
/* Read the parked PS1 backing store only outside the measured period. */
static uint32_t x_scan_vram_hash(void) {
    uint32_t h=2166136261u;
    for(uint32_t y=0;y<512u;y++)
        for(uint32_t x=0;x<1024u;x++)
            h=(h^xbox_vram_pixel(x,y))*16777619u;
    return h;
}
#include "../native_triangle.c"
#include "boot_boot.h"
#include "file_fileio.h"
#include "logging_logging.h"
#include "debug_trace.h"
#include "status_gpustat.h"
#include "write_write.h"
#include "mask_mask.h"
#include "vram_vram.h"
#include "queue_gpu_queue.h"
#include "display_display.h"
#include "pad_pad.h"
#include "sync_vsync.h"
#include "platform_title.h"
#include "platform_swap.h"
#include "input_padpoll.h"
#include "../controller_padpoll.h"
#include "overlay_overlay.h"
#include "preview_preview.h"
/* Compiled into this existing main translation unit; no Makefile object changes. */
#include "../preview_preview.c"
#include "focus_focus.h"
#include "../focus_focus.c"
#include "control_bmp.h"
#include "../control_bmp.c"
#include "step_present.h"
#include "../step_present.c"
#include "../hold_hold.c"
#include "../timing_timing.c"
#include "resume_live.h"
#include "../resume_live.c"
#include "coop_coop.h"
#include "../native_hot.h"
#include "platform_frame.h"
extern uint32_t submit_cycles_live;
#ifdef CD_FILM_disc
#include "../soundtrack/audio.h"
#endif
#include "platform_probe.inc"
#include "snapshot.inc"
#define X_live_LEAN 1
#include "precision_precision.h"
Precision_live precision_live;
#include "../renderer/bins.h"
#include "platform_bulk.inc"
#undef X_live_LEAN
#include "../session/session.h"
static int diagnostics_session=1;
#include "platform_fps.h"
static Fps_live fps_live;
#include "platform_coop.inc"
#include "../trap_trap.c"
#include "../probe_memprobe.c"
#include "../probe_trace.c"
#include "../vsync_vsync_trace.c"
#include "../context_context.c"
#include "../watch_watch.c"
#include "../target_target.c"
#include "../origin_origin.c"
#include "../dispatch_source.c"
#include "platform_checked.c"
#include "../boundary_boundary.c"
#include <stdio.h>
#include <nxdk/mount.h>
#include <string.h>
#include "image_loader.h"

static Xbox_resume_LiveStats xbox_resume_live_stats;
static int xbox_resume_guest_active;
static Xbox_coop_Coop xbox_coop_scheduler;
static uint32_t xbox_coop_ui_frames, xbox_coop_scanouts, xbox_coop_changes;
/* The automatic GPU path never needs the 640x480 CPU preview. */
static Xbox_hold_Hold *xbox_hold_display_cache;
static int x_live_preview_attempted;
static Xbox_timing_Timing xbox_timing_perf;
static uint32_t xbox_coop_last_hash, xbox_coop_has_hash, xbox_coop_scanout_failures;
static uint32_t xbox_coop_safe_yield_count; /* Only sampled at a semaphore handoff. */
static int xbox_coop_hud=1;
static void xbox_resume_present_during_guest(void);
static uint32_t xbox_sync_now_ms(void) { return (uint32_t)GetTickCount(); }
/* Park using the same worker/UI ownership protocol, without calling
 * xbox_sync_vsync_step or synthesizing a guest wait or pad event. */
void x_live_display_park(void){
    if(xbox_coop_coop_running(&xbox_coop_scheduler))
        xbox_coop_coop_yield(&xbox_coop_scheduler);
}
static void xbox_sync_wait_vblank(void) {
    /* Xbox_coop: the native guest stack remains parked on its own worker
       thread at the VSync import until the UI thread signals a resume.
       NEVER invoke pbkit from the worker. */
    if (xbox_coop_coop_running(&xbox_coop_scheduler)) {
        xbox_coop_coop_yield(&xbox_coop_scheduler);
        return;
    }
    pb_wait_for_vbl();
    if (xbox_resume_guest_active && xbox_resume_live_tick(&xbox_resume_live_stats))
        xbox_resume_present_during_guest();
}
static uint16_t xbox_preview_read_word(void *unused, uint32_t x, uint32_t y) {
    (void)unused;
    return (uint16_t)xbox_vram_pixel(x, y);
}

static uint8_t ram[SPYRO_RAM_SIZE];
static uint8_t scratch[SPYRO_SCRATCH_SIZE];
/* BSS: 1 MiB in the STOCK Xbox host RAM (not guest PS1 RAM). */
static uint8_t xbox_primitive_native_primitive_buffer[XBOX_primitive_PRIM_BYTES];
/* Actual wasm32 module/stack address ranges, backed compactly. */
static uint8_t wasm_module[4u*1024*1024];
static uint8_t wasm_stack[SPYRO_STACK_LIMIT];
static SpyroMemory memory;
#include "../renderer/control.inc"
static void xbox_coop_run_guest(void *unused) {
    (void)unused;
    /* The entire wasm2c call stack stays live between VSync handoffs.
       A trap still unwinds normally on THIS worker, and ends this run. */
    xbox_boot_advance(&memory);
    xbox_file_close_all();
}
static int xbox_debug_detail_page;
/* 40x30 snapshot cache: 4.8 KiB, deliberately no extra PS1 framebuffer. */
static uint32_t xbox_focus_zoom_level, xbox_focus_center_x, xbox_focus_center_y;
static uint32_t xbox_focus_pixels[XBOX_preview_PREVIEW_COLS * XBOX_preview_PREVIEW_ROWS];
static Xbox_preview_Probe xbox_focus_cached_probe;
static Xbox_focus_View xbox_focus_cached_view;
static int xbox_focus_dirty = 1;
static void xbox_focus_rebuild(void) {
    uint32_t gx, gy;
    uint32_t fw=xbox_display_mode_width(), fh=xbox_display_mode_height();
    uint32_t dx=xbox_display_area_x(), dy=xbox_display_area_y(), rgb=xbox_display_mode_rgb24();
    Xbox_preview_Probe check=xbox_preview_preview_probe(xbox_preview_read_word,0,dx,dy,fw,fh,rgb);
    xbox_focus_cached_probe=check;
    xbox_focus_cached_view=xbox_focus_view(fw,fh,xbox_focus_zoom_level,
                                   xbox_focus_center_x,xbox_focus_center_y);
    if (check.invalid || !xbox_focus_cached_view.width || !xbox_focus_cached_view.height) {
        xbox_focus_cached_probe.invalid=1;
        xbox_focus_dirty=0;
        return;
    }
    xbox_focus_cached_probe.nonblack=0;
    xbox_focus_cached_probe.sampled=0;
    xbox_focus_cached_probe.checksum=2166136261u;
    for (gy=0;gy<XBOX_preview_PREVIEW_ROWS;++gy)
      for (gx=0;gx<XBOX_preview_PREVIEW_COLS;++gx) {
        uint32_t c=xbox_focus_average(xbox_preview_read_word,0,dx,dy,fw,fh,rgb,
                    xbox_focus_cached_view,gx,gy);
        xbox_focus_pixels[gy*XBOX_preview_PREVIEW_COLS+gx]=c;
        ++xbox_focus_cached_probe.sampled;
        if(c) ++xbox_focus_cached_probe.nonblack;
        xbox_focus_cached_probe.checksum=(xbox_focus_cached_probe.checksum ^ c)*16777619u;
      }
    xbox_focus_dirty=0;
}
/* Xbox_control: optional on-demand full-resolution BMP export to Xbox E:.
 * No second framebuffer; exporter processes one 1923-byte scanline. */
static int xbox_control_save_status; /* 0=not tried, 1=saved, 2=open failed, 3=write failed, 4=invalid */
static Xbox_control_BmpStats xbox_control_save_stats;
static const char xbox_control_save_path[] = "E:\\OpenSpyroVRAM.bmp";
static size_t xbox_control_file_write(void *context, const void *data, size_t len) {
    return fwrite(data,1,len,(FILE *)context);
}
extern volatile uint32_t x_textured_fast;
extern uint32_t x_textured_samples,x_textured_texels;
extern uint32_t x_sample_packet_limit(void);
extern void x_sample_select_budget(uint32_t);
#include "platform_defer.h"
extern int x_live_point;
static X_backend_Burst x_backend_burst;
extern uint32_t x_live_query_tick;
static unsigned elapsed_holds_texture,two_ticks_view;
static uint32_t x_live_held,x_live_wait_cycles,x_live_hold_total;
typedef struct {
    uint32_t total,available,patches,height,unsupported,invalid,overflow,alloc,alpha,fades,ready,samples8,tiles8;
    uint32_t accepted,peak,vblanks,queued,discarded,replayed,pending,hits,saved,bright,atlas_cycles,decode_cycles;
    uint32_t held,hold_cycles,hardware_tick,guest_tick;
} X_health_Health;
static X_health_Health x_health_rows[X_sample_CAP];
static const char *x_health_name(void){
    if(x_backend_burst.title)return "TITLE";
    if(x_backend_burst.limit==X_sample_CAP)return "FLIGHT";
    return x_backend_burst.limit==X_health_CAP?(x_backend_burst.tex8?"LONG_FAST":"LONG_BASE"):x_backend_burst.mode==X_backend_SKIP?"FAST":"BASE";
}
static X_health_Health x_health_health(Xbox_gpu_GpuStats g,int fresh){
    MM_STATISTICS m={0};
    m.Length=sizeof(m);
    int ok=MmQueryStatistics(&m)==0;
    X_health_Health h={ok?m.TotalPhysicalPages:0,ok?m.AvailablePages:0,
        g.patches,g.atlas_height,g.unsupported,g.invalid,g.overflow,g.alloc_fail,
        g.alpha_skipped,g.fade_count,fresh && g.ready,x_textured_samples,x_textured_texels,xbox_write_gpu_accepted(),xbox_queue_batch_peak(),xbox_sync_vsync_waited_vblanks(),
        x_live.queued,x_live.discarded,x_live.replayed,x_live.pending,x_live_hits,x_live_saved,x_live_bright,
        g.atlas_cycles,g.decode_cycles,x_live_held,x_live_wait_cycles,
        pb_get_vbl_counter(),x_live_query_tick};
    x_live_held=x_live_wait_cycles=0;
    return h;
}
static uint32_t x_backend_csv_status;
/* Worker updates counters; UI samples only while the guest is parked. */
static Xbox_wrapped_Profile x_wrapped_profile_prev, x_wrapped_profile_delta;
static uint32_t x_wrapped_profile_last_yield, x_range_start_checks;
static Xbox_wrapped_Interval x_wrapped_detail[X_sample_CAP];
/* GPU visualisation is still diagnostic and VRAM-skipped pixels are NOT restored. */
static uint32_t x_burst_last_park_ms, x_burst_blend_packets;
static uint32_t x_burst_capture_drops, x_burst_capture_bad;
static unsigned x_live_render_failed;
static int x_capture_capture_ok;
#include "../renderer/empty.h"
static uint32_t x_capture_capture_records,worldOnlyFrame_scene,lastWorld_scene,lastNativePage_scene;
#define hasScene_scene (x_capture_capture_records || worldOnlyFrame_scene)
static uint32_t x_burst_stop_reason; /* 0=finished, 1=capture, 2=GPU, 3=slow, 4=user */
static uint32_t x_burst_wall_mean(void){
    uint32_t i;uint64_t sum=0;
    if(!x_backend_burst.count)return 0;
    for(i=0;i<x_backend_burst.count;++i)sum+=x_backend_burst.sample[i].wall_ms;
    return (uint32_t)(sum/x_backend_burst.count);
}
static uint32_t x_burst_wall_fps_x100(void){
    uint32_t i;uint64_t sum=0;
    for(i=0;i<x_backend_burst.count;++i)sum+=x_backend_burst.sample[i].wall_ms;
    if(!sum)return 0;
    return (uint32_t)((100000u*(uint64_t)x_backend_burst.count)/sum);
}
/* Xbox_backend file export is UI-thread-only, after the last paused VSync. */
#include "status_log.inc"
static void x_backend_save_results(void){
    FILE *f;uint32_t i;
    const char *name=x_backend_burst.limit==X_sample_CAP?
        (x_live_point?"E:\\OpenSpyro_FLIGHT.csv":"E:\\OpenSpyro_ORIGINAL.csv"):x_backend_burst.limit==X_health_CAP?
        (x_backend_burst.tex8?"E:\\OpenSpyro_LONG_FAST.csv":"E:\\OpenSpyro_LONG_BASE.csv"):(x_backend_burst.mode==X_backend_SKIP)?
        "E:\\OpenSpyro_FAST.csv":"E:\\OpenSpyro_BASE.csv";
    if(!x_backend_burst.count){x_backend_csv_status=4;return;}
    uint32_t end_hash=x_scan_vram_hash();
    (void)nxMountDrive('E', "\\Device\\Harddisk0\\Partition1\\");
    f=fopen(name,"wb");
    if(!f){x_backend_csv_status=2;return;}
    if(fprintf(f,"mode,frame,yield,state,stop_reason,wall_ms,work_ms,"
                 "gp0_tenths_ms,non_gp0_tenths_ms,game_fps_x100,"
                 "skipped,vertices,textured_packets,gpu_packets,"
                 "decode_ms,atlas_ms,prior_ui_submit_ms,blend_packets,"
                 "capture_drops,capture_bad_pointers,gpu_missing_textures,"
                 "fileio_tenths_ms,vram_tenths_ms,pad_tenths_ms,"
                 "overlay_tenths_ms,capture_tenths_ms,state_tenths_ms,"
                 "unattributed_tenths_ms,overbudget_tenths_ms,"
                 "fileio_calls,vram_calls,pad_calls,overlay_calls,"
                 "capture_calls,state_calls,checked_cumulative,checks_cumulative,scalar_cumulative,ram_cumulative,module_cumulative,"
                 "f3_calls,f3_cycles,g3_calls,g3_cycles,g4_calls,g4_cycles,gt4_calls,gt4_cycles,gt3_calls,gt3_cycles,blend_calls,blend_cycles,gt3_written,gt3_transparent,gt4_written,gt4_transparent,blend_written,blend_duplicates,gt3_raster_cycles,gt4_raster_cycles,blend_raster_cycles,tex4,tex8,tex15,stack,primitive,scratch,gp1,other,profile_invalid,fast_tri_cumulative,wide_tri_cumulative,fast_samples_cumulative,vram_start,vram_end,")<0 || fprintf(f,"scratch_hits,prim_hits,raw_checks,resume_cycles,rtps_calls,rtps_cycles,rtpt_calls,rtpt_cycles,mvmva_calls,mvmva_cycles,nclip_calls,nclip_cycles,rtps_hits_cumulative,gt4_optimized,world_calls,world_cycles,actors_calls,actors_cycles,model_calls,model_cycles,sky_calls,sky_cycles,otag_calls,otag_cycles,world_scratch_cumulative,world_prim_cumulative,tile_texels,clear_cycles,vbl_cycles,finish_cycles,ui_cycles,capture_span_cycles,compact_hud,scene_cycles,hud_format_cycles,hud_draw_cycles,polls,input_cycles,extra_presentations,extra_hud_cycles,extra_vbl_cycles,wait_calls,wait_timeouts,wait_cycles,wait_errors,total_pages,free_pages,atlas_patches,atlas_height,gpu_unsupported,gpu_invalid,gpu_overflow,gpu_alloc_fail,alpha_skipped,fade_quads,capture_ready,gt4_tex8_fast,atlas_tex8_fast,lifetime_packets,batch_peak,guest_vblanks,empty_before,empty_ms,queued,discarded,replayed,pending,point_filter,queue_limit,atlas_hits,atlas_saved,bright_vertices,atlas_cycles,decode_cycles,held,hold_cycles,hardware_tick,guest_tick\n")<0){
        fclose(f);x_backend_csv_status=3;return;
    }
    for(i=0;i<x_backend_burst.count;i++){
        const X_backend_Sample *s=&x_backend_burst.sample[i];
        const Xbox_wrapped_Interval *p=&x_wrapped_detail[i];
        const X_health_Health *h=&x_health_rows[i];
        const X_coop_UI *u=&x_draw_rows[i];
        const X_wait_Row *z=&x_wait_rows[i];
        const X_gte_Row *t=&x_gte_rows[i];
        const X_worker_Row *d=&x_worker_rows[i];
        if(fprintf(f,"%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,",
            x_health_name(),i+1u,s->yielded,
            x_backend_burst.state,x_burst_stop_reason,s->wall_ms,s->work_ms,
            s->gp0_tenths,s->non_gp0_tenths_ms,s->fps_x100,s->skipped,
            s->vertices,s->textured,s->packets,s->decode_ms,s->atlas_ms,
            s->submit_ms,s->blend_packets,s->capture_drops,
            s->capture_bad_pointers,s->gpu_missing_textures)<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,",
            p->tenths[X_wrapped_FILE_IO],p->tenths[X_wrapped_VRAM_TRANSFER],
            p->tenths[X_wrapped_PAD_POLL],p->tenths[X_wrapped_OVERLAY],
            p->tenths[X_wrapped_CAPTURE],p->tenths[X_wrapped_DRAW_STATE],
            p->unattributed_tenths,p->overbudget_tenths,
            p->calls[X_wrapped_FILE_IO],p->calls[X_wrapped_VRAM_TRANSFER],
            p->calls[X_wrapped_PAD_POLL],p->calls[X_wrapped_OVERLAY],
            p->calls[X_wrapped_CAPTURE],p->calls[X_wrapped_DRAW_STATE],s->checked_calls,s->checks,s->scalars,s->ram_hits,s->module_hits)<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,",
            (uint32_t)d->calls[0],(uint32_t)d->cycles[0],(uint32_t)d->calls[1],(uint32_t)d->cycles[1],(uint32_t)d->calls[2],(uint32_t)d->cycles[2])<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,",
            (uint32_t)d->calls[3],(uint32_t)d->cycles[3],(uint32_t)d->calls[4],(uint32_t)d->cycles[4],(uint32_t)d->calls[5],(uint32_t)d->cycles[5])<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,",
            (uint32_t)d->pixels.gt3_written,(uint32_t)d->pixels.gt3_transparent,(uint32_t)d->pixels.gt4_written,(uint32_t)d->pixels.gt4_transparent,(uint32_t)d->pixels.blend_written,(uint32_t)d->pixels.blend_duplicates)<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,",
            (uint32_t)d->detail.gt3,(uint32_t)d->detail.gt4,(uint32_t)d->detail.blend,(uint32_t)d->detail.tex4,(uint32_t)d->detail.tex8,(uint32_t)d->detail.tex15)<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,",
            (uint32_t)d->detail.stack,(uint32_t)d->detail.primitive,(uint32_t)d->detail.scratch,(uint32_t)d->detail.gp1,(uint32_t)d->detail.other,(uint32_t)d->invalid,
            s->fast_tri,s->wide_tri,s->fast_samples,x_scan_start_hash,end_hash)<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,",
            t->scratch,t->prim,t->raw,t->elapsed,t->g.calls[0],t->g.cycles[0],
            t->g.calls[1],t->g.cycles[1],t->g.calls[2],t->g.cycles[2],t->g.calls[3],t->g.cycles[3],t->hits)<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,",t->samples,
            t->runtime.calls[0],t->runtime.cycles[0],
            t->runtime.calls[1],t->runtime.cycles[1],
            t->runtime.calls[2],t->runtime.cycles[2],
            t->runtime.calls[3],t->runtime.cycles[3],
            t->runtime.calls[4],t->runtime.cycles[4])<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,",z->scratch,z->prim,z->texels,z->clear,
             z->vbl,z->finish,z->ui,z->capture)<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,",u->compact,u->scene,u->format,u->draw,
             u->polls,u->input,u->extra,u->extra_hud,u->extra_vbl)<0 ||
           fprintf(f,"%u,%u,%u,%u,",u->waits,u->timeouts,u->wait_cycles,u->errors)<0 ||
           fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",h->total,h->available,h->patches,h->height,
             h->unsupported,h->invalid,h->overflow,h->alloc,h->alpha,h->fades,h->ready,h->samples8,h->tiles8,h->accepted,h->peak,h->vblanks,s->empty_before,s->empty_ms,
             h->queued,h->discarded,h->replayed,h->pending,(uint32_t)x_live_point,X_live_CAP,h->hits,h->saved,h->bright,
             h->atlas_cycles,h->decode_cycles,h->held,h->hold_cycles,h->hardware_tick,h->guest_tick)<0){
            fclose(f);x_backend_csv_status=3;return;
        }
    }
    x_backend_csv_status=(fclose(f)==0)?1u:3u;
}

#include "platform_pace.h"
static X_live_Pace pace_live,intro_live,flyPace_live,menuPace_live,rescuePace_live,creditsPace_live;
static unsigned gameDue_live;
static unsigned flyHolds_live,flyElapsed_live,flyDue_live;
static unsigned splitDue_live,splitWait_live,splitBusy_live,opaque_live,packed_live;
#include "platform_cost.inc"
#define PROFILE_live 1
#include "platform_display.inc"
#include "platform_save.inc"
#include "../persistence/profile.inc"
#include "platform_save_text.inc"
static unsigned save_menu_live;
extern unsigned storage_labels_live;
#include "platform_view.h"
unsigned present_wide_live;
static unsigned last_snapshot_live,wide_capture_live,wide_snapshots_live;
#include "platform_balloon.h"
#include "../bench/scenes.h"
static unsigned lab_mode,lab_original;
static struct {unsigned frames,ms,slow,peak,worker,submissions;} dialogue_live;
#include "platform_title.inc"
#include "platform_manual.inc"
static uint64_t excluded_mixer;
#define CLOCK_live() (xbox_timing_read_tsc()-excluded_mixer)
#include "../native_hot.inc"
#undef CLOCK_live
#include "platform_picker.inc"
#ifdef OPENSPYROX_DEV
#include "platform_quick.h"
#endif
unsigned boot_level_live,boot_fly_live;
#include "platform_motion.h"
#include "platform_tour.inc"
#include "platform_sample.inc"
#include "platform_depth.inc"
#include "platform_actions.inc"
#include "route.h"
#include "../startup/launch.h"
static unsigned smoke_run,finished_run,saved_run;
static Route_run route_run;
#include "../renderer/dialogue.inc"
/* pb_finished queues work asynchronously. A free command processor
 * doesn't imply that scanout has retired the next rotating target. Check
 * the same physical address bits as pbkit's VBlank handler before writes. */
static int front_render(void){
    return displayed_render((uintptr_t)pb_back_buffer(),VIDEOREG(PCRTC_START));
}
int writable_render(void){
    if(!front_render())return 1;
    ++motion_stats_motion.front_wait;
    DWORD began=GetTickCount();
    do{
        if((DWORD)(GetTickCount()-began)>=150u)return 0;
        pb_wait_for_vbl();
    }while(front_render());
    return 1;
}
static unsigned current_level_render(unsigned state){
    // Keep histories disjoint even when all scripts report level zero.
    if(state==15 && title_word(0x80075704)<=4)return 66000u+title_word(0x800757ac);
    if(state==14 && title_word(0x8007566cu)<=3)return 65537u+title_word(0x8007566cu);
    return level_render(state,(uint16_t)title_word(0x8007596cu));
}
#include "platform_balloon.h"
static unsigned cinema_render,filmResult_render,combined_render;
static int phase_render(unsigned state){
    if(state==12)return balloon_live(state,title_word(0x80075714u),title_word(0x800777e8u));
    if(state==13){
        unsigned mode=title_word(0x80078d78u);
        // StoryIntro_Draw waits one VBlank. A midpoint would halve its clock.
        return mode!=3 && title_scene_native(mode,title_word(0x80078d88u));
    }
    if(state==14)return scripted_render(title_word(0x8007566cu)) || (cinema_render && !title_word(0x8007566cu));
    if(state==15)return title_word(0x80075704u)<=4;
    return route_pacing(state)!=0;
}
static Flip_motion flip_motion;
static unsigned enabled_motion=1;
/* Called by the worker at OT submission, before any later camera update. */
#define CHECK_RAM_phase
#include "../renderer/route.inc"
#include "diagnostics.inc"
#include "worker.inc"
#include "monitor.inc"
void pose_motion(void){
    freezeCamera_world();
    Camera_motion *p=&precision_live.motion.pose;
    precision_live.motion.pose_off_native=precision_live.motion.disabled_native;
    p->serial=precision_live.motion.serial;
    p->level=0;
    if(!title_pad.active || title_word(0x80075714u))return;
    p->state=title_word(0x800757d8u);
    if(!phase_render(p->state) || (menu_pad(p->state) && !title_word(0x800758b8u)))return;
    p->page=page_pad(p->state);
    if(p->state==12 && (title_word(0x800777e8)==4 || title_word(0x800777e8)==5))
        p->page=524;
    p->scroll=p->state==3?(int32_t)title_word(0x800757ccu):0;
    p->level=current_level_render(p->state);
    if(frozen_world && camera_world.level>=512 && camera_world.level==special_travel()){
        memcpy(p->rot,camera_world.rot,sizeof p->rot);
        memset(p->eye,0,sizeof p->eye);
        return;
    }
    memcpy(p->rot,xbox_memory_guest_checked(0x80076de4u,sizeof p->rot),sizeof p->rot);
    memcpy(p->eye,xbox_memory_guest_checked(0x80076df8u,sizeof p->eye),sizeof p->eye);
}
#include "platform_rumble.h"
#include "platform_clock.h"
#include "platform_intervals.inc"
#include "platform_debug.inc"
#include "platform_panel.inc"
extern unsigned menu_overlay_precision;
static void overlay_precision(const Picker_live *picker,const Panel_precision *ui){
    if(picker->open){
        pb_fill(18,62,596,104,0x00132233);
        pb_print("\n\n\n   LEVEL SELECT    %02u   %s\n",destination_live(picker->index),destinations_live[picker->index]);
        pb_print("   LEFT/RIGHT Level    UP/DOWN World\n   A Load    B Cancel\n");
        pb_draw_text_screen();
    }else panel_precision(ui);
}
#include "tas.inc"
#include "platform_scene.inc"
#include "platform_boot_log.inc"
#include "status_trace.inc"
extern unsigned graphics_precision;
#include "runtime.inc"
#include "log.inc"
#include "timing_log.inc"
#include "platform_status.inc"
#include "hardware.inc"
#include "queue.inc"
#include "journal.inc"
#include "summary.inc"
#include "report.inc"
static void xbox_control_save_snapshot(void) {
    uint32_t fw=xbox_display_mode_width(), fh=xbox_display_mode_height();
    uint32_t dx=xbox_display_area_x(), dy=xbox_display_area_y();
    uint32_t rgb=xbox_display_mode_rgb24();
    FILE *f;
    int ok, close_ok;
    memset(&xbox_control_save_stats,0,sizeof(xbox_control_save_stats));
    if (xbox_preview_preview_probe(xbox_preview_read_word,0,dx,dy,fw,fh,rgb).invalid) {
        xbox_control_save_status=4;
        return;
    }
    /* nxdk drive letters are not guaranteed to be mounted by the dashboard.
     * Mount E: to the ordinary Xbox data partition; an existing mount is OK. */
    (void)nxMountDrive('E', "\\Device\\Harddisk0\\Partition1\\");
    f=fopen(xbox_control_save_path,"wb");
    if (!f) { xbox_control_save_status=2; return; }
    ok=xbox_control_bmp_write(xbox_preview_read_word,0,dx,dy,fw,fh,rgb,
                        xbox_control_file_write,f,&xbox_control_save_stats);
    close_ok=(fclose(f)==0);
    xbox_control_save_status=ok && close_ok ? 1 : 3;
}
/* Xbox_step: PS1 VRAM -> Xbox pbkit 32-bit backbuffer (native scanout).
 * No second framebuffer. Only called after the guest has stopped. */
static Xbox_step_PresentStats xbox_step_present_stats;
static uint32_t xbox_step_aspect_mode; /* 0 stretch to 640x480, 1 native 1:1 */
static uint32_t xbox_step_hud=1u;
static uint32_t xbox_step_frames;
static int xbox_step_present_ok;
/* Synchronous, capped preview inside the existing guest VSync wait hook.
   pbkit is accessed by one thread; no GPU primitives or second framebuffer. */
static void xbox_resume_present_during_guest(void) {
    Xbox_step_PresentStats frame;
    uint32_t fw=xbox_display_mode_width(), fh=xbox_display_mode_height();
    uint32_t dx=xbox_display_area_x(), dy=xbox_display_area_y();
    uint32_t ow=pb_back_buffer_width(), oh=pb_back_buffer_height();
    uint32_t pitch=pb_back_buffer_pitch();
    uint32_t *surface;
    DWORD started;
    int ok;
    pb_reset();
    pb_target_back_buffer();
    started=GetTickCount();
    /* A GPU stall disables further experimental presentations after 3 tries.
       Do not write to a surface until previous GPU operations retire. */
    while (busy_wait() && (DWORD)(GetTickCount()-started)<150u) {}
    if (busy_wait()) {
        xbox_resume_live_result(&xbox_resume_live_stats,0,0,3u);
        return;
    }
    surface=(uint32_t *)pb_back_buffer();
    ok=xbox_step_present_frame(xbox_preview_read_word,0,dx,dy,fw,fh,
        xbox_display_mode_rgb24(),surface,pitch,ow,oh,0u,&frame);
    if (!ok) {
        xbox_resume_live_result(&xbox_resume_live_stats,0,0,frame.reason);
        return;
    }
    __asm__ __volatile__("sfence" ::: "memory");
    pb_erase_text_screen();
    pb_print("OPENSPYROX ALPHA: EXPERIMENTAL GUEST VSYNC PREVIEW\n");
    pb_print("WAIT:%u  SCANOUT:%u  CHANGED:%u\n",
        xbox_resume_live_stats.ticks,xbox_resume_live_stats.submitted+1u,
        xbox_resume_live_stats.changed);
    pb_print("CPU PS1 VRAM POLYGONS; PAD INPUT NOT READY\n");
    pb_draw_text_screen();
    started=GetTickCount();
    while (pb_finished() && (DWORD)(GetTickCount()-started)<150u) {}
    if (pb_finished()) {
        xbox_resume_live_result(&xbox_resume_live_stats,0,0,5u);
        return;
    }
    xbox_resume_live_result(&xbox_resume_live_stats,1,frame.fnv1a,0u);
}
/* GPU preview is opt-in. CPU renderer stays authoritative. */
static uint32_t x_backend_gpu_submit_ms;
static int x_capture_preview;
static uint32_t x_capture_capture_yield;
static int selected;
static int loaded_overlay = -1;
static SpyroLoadReport main_report;
static SpyroLoadReport selected_report;

#include "../renderer/pair.inc"
static void launch_launch(enum Mode_mode mode){
    if(mode!=Both_mode){start_mode(mode);return;}
    measure_measure=game_world=sweep_launch=actions_enabled_live=1;
    suite_tour.stage=SCAN_tour;
    detail_choice_live=BENCH_MAX_live;
    boot_level_live=level_tour(0);
    enabled_motion=0;
}
static void reset_main(void) {
    spyro_memory_init(&memory, ram, scratch);
    spyro_memory_set_wasm(&memory, wasm_module, sizeof(wasm_module),
                          wasm_stack, sizeof(wasm_stack));
    xbox_primitive_prim_attach(&memory, xbox_primitive_native_primitive_buffer,
                       sizeof(xbox_primitive_native_primitive_buffer));
    xbox_memory_attach_memory(&memory);
    x_textured_fast=x_wait_fast=x_raster_fast=x105_fast=x_gte_fast=x_gte_profile=x_scan_fast=0; x_worker_enabled=0; xbox_direct_direct_set(0); xbox_math_scalar_set(0); xbox_range_range_set(0); x_counter_mode=X_counter_IDLE; xbox_checked_memory_fast_set(0u);
    xbox_watch_watch_reset();
    xbox_watch_watch_start();
    xbox_target_target_reset();
    xbox_origin_origin_reset();
    xbox_dispatch_source_reset();
    xbox_dispatch_source_begin();
    xbox_target_target_begin();
    x_live_held=x_live_wait_cycles=x_live_hold_total=0;
    x_live_cache=0;
    xbox_vram_vram_reset();
    xbox_write_gpu_reset();
    extern unsigned run_stats_live[3];
    run_stats_live[0]=run_stats_live[1]=run_stats_live[2]=0;
    xbox_queue_queue_reset();
    xbox_display_display_reset();
    xbox_state_gpu_reset();
    xbox_packet_packet_reset();
    xbox_bridge_bridge_reset();
    xbox_pad_pad_reset();
    xbox_sync_vsync_set_hooks(xbox_sync_now_ms, xbox_sync_wait_vblank);
    x_live_render_failed=0;
    card_probe=(CardProbe){0}; title_pad=(TitlePad){0}; title_count=0;additive_live=rescue_live=0;fps_live=(Fps_live){0};sync_live=(Sync_live){0};x_live_splits=x_live_groups=0;flyHolds_live=flyElapsed_live=flyDue_live=0;gameDue_live=0;pace_live=intro_live=flyPace_live=menuPace_live=rescuePace_live=creditsPace_live=(X_live_Pace){0};
    memset(&creditsLog_live,0,sizeof creditsLog_live);
    splitDue_live=splitWait_live=splitBusy_live=opaque_live=packed_live=0;
    picker_live=(Picker_live){0};
    flip_motion=(Flip_motion){0};
    motion_stats_motion=(MotionStats_motion){0};
    submissions_motion=0;
    cheat_open_live=0;
    reset_geo_live();light_live=trial_live=0;cost_live=(TrialCost_live){0};memset(&debug_live,0,sizeof debug_live);dbg_layers_live=filter_live=suppressed_live=0;dbg_end_live();
    x_live_sample=0;memset(&costs_live,0,sizeof costs_live);
    memset(level_live,0,sizeof level_live);
    rescue_play_live=(Play_live){0};clear_stages_live();memset(play_levels_live,0,sizeof play_levels_live);sampling_live=0;
    x_live_swap=(X_live_Swap){0};
    xbox_sync_vsync_reset();
    xbox_input_padpoll_reset();
    xbox_overlay_overlay_reset();
    xbox_focus_zoom_level=0;
    xbox_focus_center_x=xbox_focus_center_y=0;
    xbox_focus_dirty=1;
    xbox_resume_guest_active=0;
    xbox_coop_coop_init(&xbox_coop_scheduler);
    xbox_trap_trace_reset();
    xbox_memory_memprobe_reset();
    xbox_checked_reset();
    xbox_probe_reset(0);
    xbox_vsync_vsync_reset();
    xbox_coop_ui_frames=xbox_coop_scanouts=xbox_coop_changes=0;
    xbox_coop_last_hash=xbox_coop_has_hash=xbox_coop_scanout_failures=0;
    xbox_coop_safe_yield_count=0;
    xbox_coop_hud=1;
    xbox_resume_live_reset(&xbox_resume_live_stats);
    xbox_hold_hold_reset(xbox_hold_display_cache);
    xbox_timing_timing_reset(&xbox_timing_perf);
    xbox_wrapped_profiler_reset();
    xbox_checked_guest_reset();
    memset(&x_wrapped_profile_prev,0,sizeof(x_wrapped_profile_prev));
    memset(&x_wrapped_profile_delta,0,sizeof(x_wrapped_profile_delta));
    memset(x_wrapped_detail,0,sizeof(x_wrapped_detail));
    x_wrapped_profile_last_yield=0u;
    xbox_timing_gpu_profile_reset();
    xbox_imports_profile_reset();
    xbox_capture_capture_reset();
    x_live_spill_enable(0);x_live_peak=(X_live_Burst){0};
    xbox_backend_skip_reset();
    x_backend_init(&x_backend_burst); x_math_seek=(X_math_Seek){0};
    x_backend_csv_status=0;x_backend_gpu_submit_ms=0;
    x_burst_last_park_ms=x_burst_blend_packets=x_burst_capture_drops=x_burst_capture_bad=0;
    x_burst_stop_reason=0;
    x_capture_preview=0;x_capture_capture_yield=0;x_capture_capture_ok=0;x_capture_capture_records=0;
    xbox_step_aspect_mode=0u;
    xbox_step_hud=1u;
    xbox_step_frames=0u;
    xbox_step_present_ok=0;
    memset(&xbox_step_present_stats,0,sizeof(xbox_step_present_stats));
    xbox_control_save_status=0;
    memset(&xbox_control_save_stats,0,sizeof(xbox_control_save_stats));
    main_report = spyro_apply_image(&memory, &g_data_main);
    xbox_watch_watch_after_image();
    xbox_target_target_after_image();
    xbox_dispatch_source_after_image();
    loaded_overlay = -1;
    selected_report.ok = 0;
}
static void apply_overlay(void) {
    /* Only the original overlay's .rodata/.data gets copied. Its game code
       already belongs to the WASM module and isn't executed in this build. */
    if (g_data_overlay_count > 0) {
        selected_report = spyro_apply_image(&memory, &g_data_overlays[selected]);
        loaded_overlay = selected_report.ok ? selected : -1;
    }
}
/* UI only. The scene was validated while parked at midpoint submission.
 * Subsequent polling reads only the immutable GPU page and latched UI
 * values. Neither guest memory nor the capture recorder is accessed here. */
static unsigned pauseQueued_pause,readMs_pause,readCount_pause;
static DWORD inputMs_pause,guestMs_pause;
extern unsigned pauseCopyMs_pause,pauseCopyCount_pause;
// Latch only after pb_finished accepts the frame. A rejected endpoint
// must never cause the next full gameplay submission to be skipped.
static void queuedPause_pause(void){
    if(pauseCopyCount_pause && savedPauseLevel_pause())pauseQueued_pause=1;
}
static void endpoint_pacing(int valid,unsigned level){
    unsigned tick=pb_get_vbl_counter(),retry=flip_motion.pending==2;
    int polling=flip_motion.pending==POLL_ENDPOINT_input;
    if(!take_motion(&flip_motion,tick,level,valid,tick!=flip_motion.tick && busy_wait(),&motion_stats_motion))return;
    if(front_render()){
        ++motion_stats_motion.front_drop;
        return;
    }
    uint64_t start=xbox_timing_read_tsc();
    pb_reset();pb_target_back_buffer();
    pb_fill(0,0,pb_back_buffer_width(),pb_back_buffer_height(),flip_motion.bg);
    pb_erase_depth_stencil_buffer(0,0,pb_back_buffer_width(),pb_back_buffer_height());
    if(endpoint_render_motion()){
        if(flip_motion.hud && menu_pad(flip_motion.state) && (picker_precision.open || frozen_precision.open)){
            pb_erase_text_screen();
            overlay_precision(&picker_precision,&frozen_precision);
        }
        if(uncappedBenchmark){
            pb_erase_text_screen();
            pb_print("\n\n\n    ALPHA %sUNCAPPED BENCHMARK\n    DISPLAY HOLDS WHILE RENDERING OFFSCREEN\n    WAIT FOR RESULTS OR HOLD START + BACK\n",benchmarkMode==Second_mode?"2/2 ":"");
            pb_draw_text_screen();
        }else if(flip_motion.hud)drawfps_live(fps_live.tenths,flip_motion.wide);
        if(!pb_finished()){
            queuedPause_pause();
            present_live(&fps_live,GetTickCount());
            ++submissions_motion; ++displays_world; if(profile_profile && !uncappedBenchmark)frame_profile(xbox_timing_read_tsc());
            ++motion_stats_motion.ends;
            ++motion_stats_motion.by[motion_stats_motion.queued].end;
            ++motion_stats_motion.completed[flip_motion.state];
            motion_stats_motion.recovered+=retry;
            motion_stats_motion.completed_no_hold+=polling;
            motion_stats_motion.menu_ends+=menu_pad(flip_motion.state);
            motion_stats_motion.rescue_ends+=flip_motion.state==8;
            ++xbox_coop_ui_frames;
        }else ++motion_stats_motion.busy;
    }else ++motion_stats_motion.lost;
    motion_stats_motion.work_us+=(uint32_t)(xbox_timing_read_tsc()-start)/733;
}
static int launch_guest(void){
    xbox_debug_trace_reset();
    if(!xbox_coop_coop_start(&xbox_coop_scheduler,xbox_coop_run_guest,0))return 0;
    xbox_timing_timing_resume(&xbox_timing_perf,GetTickCount());
    return 1;
}
#include "../cinematic/trigger.h"
#ifdef CD_FILM_disc
#include "../disc/play.inc"
#endif
#include "../controls/input.h"
int main(void) {
    SDL_GameController *pad = NULL;
    int old[SDL_CONTROLLER_BUTTON_MAX] = {0};
    DWORD reboot_start = 0;
    int result, i;
    reset_main();

    XVideoSetMode(640,480,32,REFRESH_DEFAULT);
    align_live=XVideoGetMode().refresh==REFRESH_60HZ;
    pb_extra_buffers(1);
    result = pb_init();
    if (result != 0) return result;
    pb_show_front_screen();
    SDL_Init(SDL_INIT_GAMECONTROLLER);
    (void)nxMountDrive('E',"\\Device\\Harddisk0\\Partition1\\");
    load_display_live();
    load_profile_live();
    open_live();
    unsigned audioBoot_audio=0,audioSaved_audio=0;
    if (SDL_NumJoysticks() > 0 && SDL_IsGameController(0))
        pad = SDL_GameControllerOpen(0);
    int booting=1,warming=0,choose_live=0;
#ifdef OPENSPYROX_DEV
    /* Give SDL time to enumerate a held R3 for Quick Start. */
    DWORD launch_time=GetTickCount();
    Quick_live quick={0};
#endif
    unsigned stick_pad=0,click_pad=0;
    while (1) {
        SDL_Event event;
        int b[SDL_CONTROLLER_BUTTON_MAX] = {0};
        const DataImage *ov = NULL;
        uint64_t input_draw=xbox_timing_read_tsc();
        while (SDL_PollEvent(&event)) {
            if(pad && event.type==SDL_CONTROLLERDEVICEREMOVED && !SDL_GameControllerGetAttached(pad)){
                stop_view();
                SDL_GameControllerClose(pad);
                motor_pad_view=pad=NULL;
            }
            if (event.type == SDL_CONTROLLERDEVICEADDED && !pad &&
                SDL_IsGameController(event.cdevice.which))
                pad = SDL_GameControllerOpen(event.cdevice.which);
        }
        motor_pad_view=pad;
        if (pad) for (i = 0; i < SDL_CONTROLLER_BUTTON_MAX; ++i)
            b[i] = SDL_GameControllerGetButton(pad, (SDL_GameControllerButton)i) != 0;
        extern unsigned armPause_pause;
        extern int holdCapture_pause(void);
        extern unsigned pauseReason_pause,submittedMenu_pause;
        static unsigned deferredStart_pause,startDown_pause,physicalStart_pause,pressLatch_pause;
        static DWORD startTick_pause;
        static unsigned timingPause_pause,menuMs_pause,sentStart_pause;
        unsigned startNow_pause=b[SDL_CONTROLLER_BUTTON_START] && !b[SDL_CONTROLLER_BUTTON_BACK];
        if(!smoke_run && startNow_pause && !physicalStart_pause && game_world && enabled_world && !cinema_render && !sweep_launch &&
           !auto_scene && !precision_live.motion.pose.state){
            extern unsigned referencePause_pause;
            referencePause_pause=reference_start(diagnostics_session,pad && axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT)>.5f);
            startTick_pause=GetTickCount();
            timingPause_pause=1;
            menuMs_pause=inputMs_pause=guestMs_pause=sentStart_pause=0;
            pauseQueued_pause=pauseCopyCount_pause=pauseCopyMs_pause=0;
            readMs_pause=readCount_pause=0;
            pressLatch_pause=armPause_pause=pauseReason_pause=1;
        }
        physicalStart_pause=startNow_pause;
        if(auto_scene && !report_scene.done && xbox_coop_scheduler.paused &&
           (x_backend_burst.state==X_backend_CANCELLED || x_backend_burst.state==X_backend_DONE || x_burst_stop_reason)){
            run_scene.done=5;
            monitor_scene();
        }
        if(finished_run || tourResult_launch || filmResult_render){
            if(b[SDL_CONTROLLER_BUTTON_START] && b[SDL_CONTROLLER_BUTTON_BACK]){
                DWORD now=GetTickCount();
                if(!reboot_start)reboot_start=now;
                if((DWORD)(now-reboot_start)>=1500u)HalReturnToFirmware(HalRebootRoutine);
            }else reboot_start=0;
            if(busy_wait())continue;
            pb_reset();pb_target_back_buffer();
            pb_fill(0,0,pb_back_buffer_width(),pb_back_buffer_height(),0xff101624);
            pb_erase_text_screen();

            pb_print("    AUDIO.TXT %s   UNDERRUNS %u\n",x_live_exported?"SAVED":"WRITE FAILED",ring_live.underruns);
            if(finished_run && enabled_replay){
                pb_print("    ALPHA STONE HILL ROUTE   %s   ERROR %u\n",done_replay?"MATCH":"STOPPED",error_replay);
                pb_print("    CHECKS %u/%u   PHASE %u\n",matched_replay+test_route.checks,count_replay+expected_route,test_route.phase);
                pb_print("    TAS.CSV %s    START + BACK TO REBOOT\n",saved_run?"SAVED":"WRITE FAILED");
                pb_draw_text_screen();while(pb_finished()){}
                continue;
            }
            if(finished_run && campaignState.active){
                pb_print("    ASSISTED CAMPAIGN %s   LEVEL %u  ERROR %u\n",
                    campaignState.done?"DONE":"STOPPED",campaignState.level,campaignState.error);
                pb_print("    VISITS %u   RIDES %u   FLIGHTS %u   BOSSES %u   ENDINGS %u\n",
                    campaignState.visits,campaignState.rides,campaignState.flights,campaignState.bosses,campaignState.endings);
                pb_print("    CHECKPOINTS %u   WRITE ERRORS %u\n",sequence_campaignB,failures_campaignB);
                if(!campaignState.late)verdict_check();
                if(campaignState.late)pb_print("    FINAL.CSV %s    START + BACK TO REBOOT\n",saved_run?"SAVED":"WRITE FAILED");
                else pb_print("    CAMPAIGN.CSV %s    START + BACK TO REBOOT\n",saved_run?"SAVED":"WRITE FAILED");
                pb_draw_text_screen();while(pb_finished()){}
                continue;
            }
            if(finished_run){
                pb_print("    INPUT CHECK %s   STEP %u   ERROR %u\n",
                    route_run.done?"DONE":"STOPPED",route_run.step,route_run.error);
                pb_print("    ROUTE.CSV %s    START + BACK TO REBOOT\n",saved_run?"SAVED":"WRITE FAILED");
                pb_draw_text_screen();while(pb_finished()){}
                continue;
            }
            if(filmResult_render){
                unsigned complete_render=cinemaDraws_render[0] && cinemaDraws_render[1] &&
                                     cinemaDraws_render[2] && cinemaDraws_render[3];
                pb_print("\n\n    ALPHA SCENE TOUR   %s\n",filmResult_render!=1?"STOPPED":
                         complete_render?"FINISHED":"MISSING NATIVE DRAWS");
                pb_print("    NATIVE TERRAIN DRAWS\n");
                pb_print("    TITLE %u   OPENING %u\n",cinemaDraws_render[0],cinemaDraws_render[1]);
                pb_print("    ENDING %u   120 PERCENT %u\n",cinemaDraws_render[2],cinemaDraws_render[3]);
                pb_print("    ZERO MEANS NO NATIVE DRAW RECORDED\n");
                pb_print("    SCENES.CSV %s\n",logError_world?"CHECK FILE":"SAVED");
                pb_print("    HOLD START + BACK TO REBOOT\n");
                pb_draw_text_screen();while(pb_finished()){}
                continue;
            }
            pb_print("\n\n    ALPHA   ALL LEVEL TOUR   %s\n",finished_launch && checked_match==13696 && n_tour==13696 && !suite_tour.error && !tour_live.error && !act_live.error?"COMPLETE":"INCOMPLETE");
            pb_print("    LEVEL %u/35   ROWS %u/13696\n",suite_tour.slot+1,n_tour);
            pb_print("    SCAN %u  LOAD %u  ACTION %u  FLAGGED %u\n",suite_tour.error,tour_live.error,act_live.error,flags_launch);
            pb_print("    NATIVE DRAWS VERIFIED %u   GEOMETRY ERRORS %u\n",checked_match,telemetry_world[8]);
            pb_print("    DIRECT POLYS %u   FALLBACK %u\n",direct_launch,fallback_launch);
            if(combined_render)pb_print("    SCENES %s   ARTISANS %u DRAWS\n",
                sceneMask_render==15?"4/4":"CHECK LOG",bridgeDraws_render);
            pb_print("    TOUR.CSV %s\n",saved_tour?"SAVED":"WRITE FAILED");
            pb_print("    MODELS.CSV %s\n",logError_world?"WRITE FAILED":"SAVED");
            pb_print("    HOLD START + BACK TO REBOOT\n");
            pb_draw_text_screen();while(pb_finished()){}
            continue;
        }
        if(report_scene.done){
            if(b[SDL_CONTROLLER_BUTTON_START] && b[SDL_CONTROLLER_BUTTON_BACK]){
                DWORD now=GetTickCount();
                if(!reboot_start)reboot_start=now;
                if((DWORD)(now-reboot_start)>=1500u)HalReturnToFirmware(HalRebootRoutine);
            }else reboot_start=0;
            if(busy_wait())continue;
            pb_reset();pb_target_back_buffer();
            pb_fill(0,0,pb_back_buffer_width(),pb_back_buffer_height(),0xff101624);
            pb_erase_text_screen();

            if(benchmarkMode==Second_mode){
                pb_print("\n\n    ALPHA COMBINED BENCHMARK\n\n");
                pb_print("    1  PACED %u.%u FPS   %u SECONDS\n",paced_mode.tenths/10,paced_mode.tenths%10,paced_mode.seconds);
                pb_print("    BENCH.CSV SAVED   ROWS %u\n",paced_mode.rows);
                pb_print("    FLAGS %u  ERRORS %u  TIMEOUTS %u\n\n",paced_mode.flags,paced_mode.errors,paced_mode.timeouts);
                pb_print("    2  UNCAPPED\n");
            }else pb_print("\n\n\n    ALPHA NATIVE ARTISANS BENCHMARK\n\n");
            pb_print("    %s  RESULT %u  FLAGS %u\n",report_scene.done==1?(report_scene.miss?"REVIEW":"COMPLETE"):"INCOMPLETE",report_scene.done,report_scene.miss);
            unsigned avg_scene=average_mode();
            pb_print("    AVG %u.%u %s   %u SECONDS\n",avg_scene/10,avg_scene%10,uncappedBenchmark?"DRAWS/S":"FPS",report_scene.elapsed/1000);
            pb_print("    PORTAL MASK %u   STONES %u\n",run_scene.portalMask,run_scene.opened);
            pb_print("    DRAWS %u   HALF %u\n",terrainFrames_world,halfFrames_world);
            pb_print("    GEOMETRY ERRORS %u   TIMEOUTS %u\n",telemetry_world[8],telemetry_world[19]);
            pb_print("    SKY CACHE %u KB   INIT %d\n",cacheBytes_uncapped/1024,failure_world);
            pb_print("    WORLD ONLY %u   STOP %u\n",nativeOnly_scene,x_burst_stop_reason);
            pb_print("    %s %s  ROWS %u\n",uncappedBenchmark?"RAW.CSV":"BENCH.CSV",report_scene.saved?"SAVED":"WRITE FAILED",report_scene.count);
            if(failed_phase)pb_print("    CHECKPOINT ERROR %u   RUN RAW ONLY\n",failed_phase);
            else if(benchmarkMode==Both_mode)pb_print("    PASS 2 SKIPPED   CHECK PASS 1\n");
            if(benchmarkMode==Second_mode)pb_print(report_scene.done==1 && report_scene.saved &&
                !paced_mode.flags && !report_scene.miss?"    BOTH PASSES COMPLETE\n":"    CHECK BOTH RESULTS\n");
            pb_print("    HOLD START + BACK TO REBOOT\n");
            pb_draw_text_screen();while(pb_finished()){}
            continue;
        }
        if(active_camera){
            if(b[SDL_CONTROLLER_BUTTON_START] && b[SDL_CONTROLLER_BUTTON_BACK]){
                DWORD now=GetTickCount();
                if(!reboot_start)reboot_start=now;
                if((DWORD)(now-reboot_start)>=1500u)HalReturnToFirmware(HalRebootRoutine);
            }else reboot_start=0;
            if(!busy_wait())frame_camera(pad);
            continue;
        }
        /* Retain a brief R3 press across worker polls until the next
         * cooperative input sample. Never carry the boot shortcut through. */
        unsigned down_pad=b[SDL_CONTROLLER_BUTTON_RIGHTSTICK];
        if(!pad || booting || warming || actions_enabled_live || b[SDL_CONTROLLER_BUTTON_BACK])click_pad=0;
        else if(down_pad && !stick_pad)click_pad=1;
        stick_pad=down_pad;
        if(in_intro_live && !b[SDL_CONTROLLER_BUTTON_BACK])
            poll_skip_live((b[SDL_CONTROLLER_BUTTON_A]?PAD_CROSS:0) |
                         (b[SDL_CONTROLLER_BUTTON_START]?PAD_START:0));
        if(x_live_terminal){
            stop_view();
            if((!lab_mode || (lab_saved && lab_count==TOTAL)) && export_ready_audio()){stop_view();HalReturnToFirmware(HalRebootRoutine);}
            if(b[SDL_CONTROLLER_BUTTON_START] && b[SDL_CONTROLLER_BUTTON_BACK]){
                DWORD now=GetTickCount();
                if(!reboot_start)reboot_start=now;
                if((DWORD)(now-reboot_start)>=1500u){stop_view();HalReturnToFirmware(HalRebootRoutine);}
            }else reboot_start=0;
            if(!xbox_coop_scheduler.paused && !xbox_coop_scheduler.joined)
                (void)x_coop_poll(&xbox_coop_scheduler,1);
            if(busy_wait())continue;
            pb_reset();pb_target_back_buffer();
            pb_fill(0,0,pb_back_buffer_width(),pb_back_buffer_height(),0x00101624);
            pb_erase_text_screen();
            if(suite_tour.stage){
                pb_print("SUITE %u/4  SCAN %u/17920  SAVED %u\n",suite_tour.stage,n_tour,saved_tour);
                pb_print("SLOT %u  TICK %u  OVERLAPS %u\n",suite_tour.slot,suite_tour.tick,suite_tour.overlaps);
                pb_print("ERROR %u  LOADER %u  LAB %u/5184  ERROR %u  SAVED %u\n",suite_tour.error,tour_live.error,lab_count,lab_error,lab_saved);
            }
            if(benchmarkRoute.selected){
                pb_print("AUTO 30/60   %u / %u   ERROR %u   SAVED %u\n",recorded_route,CAP_route,benchmarkRoute.error,saved_route);
            }else if(actions_enabled_live){
                pb_print("TERRAIN %s   %u / %u CORNERS MOVED\n",
                        precision_live.changed?"ACTIVE":"FAILED",precision_live.changed,precision_live.corners);
                if(tour_enabled_live && detail_run_live!=2){
                    pb_print("MAX TOUR %s  %u / %u  ERROR %u\n",tour_live.samples==tour_goal_live()?"COMPLETE":"PARTIAL",tour_live.samples,tour_goal_live(),tour_live.error);
                    pb_print("ACTOR CORNERS %u + %u   SPYRO %u\n",precision_live.moved[0],precision_live.moved[1],precision_live.moved[2]);
                    pb_print("TOUR CSV %s   %u MS\n",tour_live.saved?"SAVED":"WRITE FAILED",tour_live.wall);
                }
                if(detail_run_live){
                    pb_print("DETAIL %s  %u / %u  ERROR %u\n",detail_count_live==DETAIL_KEYS_live?"COMPLETE":"PARTIAL",detail_count_live,DETAIL_KEYS_live,tour_live.error);
                    pb_print("DETAIL CSV %s  VISUAL CSV %s\n",detail_saved_live?"SAVED":"WRITE FAILED",visual_saved_live?"SAVED":"WRITE FAILED");
                }
                if(detail_run_live!=2){
                    pb_print("ACTIONS %s  FRAMES %u  ERROR %u\n",act_live.done?"COMPLETE":"PARTIAL",act_live.frames,act_live.error);
                    pb_print("RUN %u  JUMP %u  CHARGE %u  ENEMY %u  DRAGON %u\n",
                        act_live.ran,act_live.landed,act_live.charged,act_live.defeated,act_live.rescued);
                    pb_print("ACTION AND CLOCK CSV %s\n",act_live.saved && interval_saved_live?"SAVED":"WRITE FAILED");
                }
            }else if(lab_mode)pb_print("STRESS LAB   %u / %u   ERROR %u   SAVED %u\n",lab_count,TOTAL,lab_error,lab_saved);
            else pb_print("XBOX_launch  GAMEPLAY LOGS\n");
            if(!status_saved_audio || !trace_saved_audio || boot_status!=1 || x_backend_csv_status!=1 ||
               (!short_live && (!hot_saved_audio || (debug_live.runs && !bench_saved_audio))))
                pb_print("LOG EXPORT INCOMPLETE - CHECK E DRIVE\n");
            if(short_live && (!mid_saved_stats || !mid_complete_audio))
                pb_print("MIDPOINT TEST INCOMPLETE\n");
            if(blocked_live || errors_live)pb_print("SAVE DATA ERROR - CHECK UDATA\n");
            if(icon_error_live)pb_print("SAVE ICON WRITE FAILED\n");
            if(save_error_live || detail_save_error_live)pb_print("VIDEO PREFERENCE SAVE FAILED\n");
            if(xbox_coop_scheduler.paused)
                pb_print(x_live_exported?"AUDIO LOG SAVED\n":"AUDIO EXPORT FAILED\n");
            else pb_print(xbox_coop_scheduler.joined?"AUDIO WORKER STOPPED\n":"SAVING AUDIO LOG...\n");
            pb_print("HOLD START + BACK TO REBOOT\n");
            pb_draw_text_screen();
            while(pb_finished()){}
            continue;
        }
        if(booting){
            choose_live=boot_start(choose_live,b[SDL_CONTROLLER_BUTTON_RIGHTSTICK],b[SDL_CONTROLLER_BUTTON_BACK]);
            if(choose_live==MANUAL_start || !main_report.ok){
                booting=0;
#ifdef OPENSPYROX_DEV
            }else if((DWORD)(GetTickCount()-launch_time)<500u){
                pb_wait_for_vbl();
                continue;
#endif
            }else{
                int action=boot_action(xbox_guest_report()->step);
                if(action==BOOT_INIT || action==BOOT_ADVANCE){
                    int previous=xbox_guest_report()->step;
                    if(action==BOOT_INIT)xbox_guest_instantiate_once(&memory);
                    else xbox_boot_advance(&memory);
                    if(xbox_guest_report()->step<=previous)booting=0;
                    continue;
                }
                if(action==BOOT_LAUNCH && !choose_live){
                    game_world=enabled_motion=1;
#ifdef OPENSPYROX_DEV
                }else if(action==BOOT_LAUNCH && choose_live){
                    unsigned keys=(b[SDL_CONTROLLER_BUTTON_RIGHTSTICK]?PAD_R1:0) |
                        (b[SDL_CONTROLLER_BUTTON_LEFTSTICK]?PAD_L1:0) |
                        (b[SDL_CONTROLLER_BUTTON_START]?PAD_START:0) |
                        (b[SDL_CONTROLLER_BUTTON_DPAD_LEFT]?PAD_LEFT:0) |
                        (b[SDL_CONTROLLER_BUTTON_DPAD_RIGHT]?PAD_RIGHT:0) |
                        (b[SDL_CONTROLLER_BUTTON_DPAD_UP]?PAD_UP:0) |
                        (b[SDL_CONTROLLER_BUTTON_DPAD_DOWN]?PAD_DOWN:0) |
                        (b[SDL_CONTROLLER_BUTTON_X]?PAD_SQUARE:0) |
                        (b[SDL_CONTROLLER_BUTTON_A]?PAD_CROSS:0) |
                        (b[SDL_CONTROLLER_BUTTON_B]?PAD_CIRCLE:0) |
                        (b[SDL_CONTROLLER_BUTTON_Y]?PAD_TRIANGLE:0);
                    int show=quick_live(&quick,keys,pad && SDL_GameControllerGetAttached(pad),&boot_level_live);
                    if(show){
                        if(busy_wait())continue;
                        pb_reset();pb_target_back_buffer();
                        pb_fill(0,0,pb_back_buffer_width(),pb_back_buffer_height(),0xff101624);
                        pb_erase_text_screen();
                        pb_print("\n\n    OPENSPYROX ALPHA   QUICK START\n\n");
                        pb_print("    %02u  %s\n",destination_live(quick.index),destinations_live[quick.index]);
                        pb_print("    LEFT RIGHT LEVEL   UP DOWN WORLD\n\n");
                        pb_print("    LT + RT + A   NATIVE TERRAIN TOUR\n");
                        pb_print("    35 LEVELS + GEM CHECK   TOUR + MODELS\n\n");
                        pb_print("    A QUICK PLAY     B NATIVE GAME + SAVES\n");
                        pb_print("    RT+B AUTO SCENE TOUR\n    R3+A CLASSIC     LT+A VIEWER\n");
                        pb_print("    X AUTO 30/60     Y STRESS LAB   L3+R3+A ROUTE\n");
                        pb_print("    L3+B INPUT CHECK   ADD LT FOR FAIRY REPLAY\n    L3+R3+B ASSISTED CAMPAIGN + SAVE TEST\n    ADD LT FOR FINAL WORLD\n    START SCENES + 35 LEVELS    R3+START LEGACY\n");
                        pb_draw_text_screen();
                        while(pb_finished()){}
                        continue;
                    }
                    if(keys==(PAD_L1|PAD_R1|PAD_CROSS) && pad &&
                       axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT)<=.5f &&
                       axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)<=.5f){
                        enabled_replay=1;boot_level_live=0;keys=PAD_CIRCLE;
                    }
                    if(pad && (keys&PAD_CROSS) && !quick.actions && !quick.stress &&
                       !(keys&PAD_CIRCLE) && axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT)>.5f){
                        if(axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>.5f)
                            launch_launch(select_mode(b[SDL_CONTROLLER_BUTTON_LEFTSTICK],b[SDL_CONTROLLER_BUTTON_RIGHTSTICK]));
                        else {request_camera=1;boot_level_live=10;}
                    }
                    if(!auto_scene && !sweep_launch && !request_camera && pad && (keys&PAD_CROSS) && !quick.actions && !quick.stress &&
                       !(keys&(PAD_CIRCLE|PAD_R1)) && boot_level_live){
                        game_world=1;enabled_motion=1;
                    }
                    smoke_run=selectRoute_run(keys,pad && SDL_GameControllerGetAttached(pad),
                         pad && axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>.5f);
                    campaignState.active=selectCampaign_campaign(keys,pad && SDL_GameControllerGetAttached(pad),
                         pad && axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>.5f);
                    campaignState.late=campaignState.active && axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT)>.5f;
                    smoke_run|=campaignState.active || enabled_replay;
                    route_run.extended=smoke_run && axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT)>.5f;
                    combined_render=quick.suite==2;
                    if(combined_render || ((keys&PAD_CIRCLE) && !boot_level_live)){
                        game_world=enabled_motion=1;
                        cinema_render=combined_render || (pad && axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)>.5f);
                        if(combined_render)quick.suite=0;
                    }
                    benchmarkRoute.selected=quick.paired;
                    suite_tour.stage=sweep_launch?SCAN_tour:quick.suite?ACTION_tour:0;
                    lab_mode=quick.stress;
                    if(benchmarkRoute.selected)enabled_motion=0;
                    probes_probes=quick.tour==4;
                    short_live=quick.tour==3 || probes_probes;
                    detail_run_live=short_live?0:quick.tour;
                    tour_enabled_live=tour_data_live.selected=!!quick.tour;
                    if(detail_run_live==2)tour_live.index=TOUR_PAGES_live;
                    actions_enabled_live=sweep_launch || quick.actions;
                    if(actions_enabled_live || lab_mode)detail_choice_live=BENCH_MAX_live; /* session only */
                    if(campaignState.late)boot_level_live=60;
                    boot_fly_live=boot_level_live?600u:0u;
#endif
                }
                booting=0;
                if(action==BOOT_LAUNCH){
                    if(xbox_memory_guest_valid(0x80010000u,0xcc0))
                        save_menu_live=save_text_live(xbox_memory_guest_checked(0x80010000u,0xcc0),0xcc0);
                    diagnostics_session=testing_session(cinema_render,actions_enabled_live,boot_level_live,tour_enabled_live,
                                              sweep_launch,auto_scene,lab_mode,request_camera);
                    save_enabled_live=!diagnostics_session && !smoke_run;
                    if(smoke_run || cinema_render || sweep_launch)runId_run=(unsigned)xbox_timing_read_tsc()|1;
                    if(!migrate_title_live())++errors_live;
                    x_live_begin();
                    boot_begin=boot_last=GetTickCount();
                    if(launch_guest()){
                        xbox_coop_scheduler.auto_play=1;
                        warming=1;
                        x_live_auto_launch=1;
                        memcpy(old,b,sizeof old);
                        continue;
                    }
                }
            }
        }
        /* Polling leads into park detection and belongs to the active worker interval. */
        if(x_backend_burst.state==X_backend_RUNNING){
            x_draw_pending.input+=(uint32_t)(xbox_timing_read_tsc()-input_draw);
            ++x_draw_pending.polls;
        }
        /* Xbox_coop guest cooperatively suspended at each VSync import.
           The guest's wasm2c C stack is preserved on its own worker.
           NEVER read guest state if the worker is not parked. */
        if (xbox_coop_coop_running(&xbox_coop_scheduler)) {
            int defer_coop=0;
            if(x_coop_wait_mode(x_backend_burst.state,x_backend_burst.mode,xbox_coop_scheduler.paused)){
                // An endpoint due now can expire while waiting for the worker.
                // Only read the already frozen display page on this path.
                if(flip_motion.pending && poll_endpoint_input(&flip_motion,pb_get_vbl_counter()))
                    endpoint_pacing(!x_backend_burst.cancel_request && !x_burst_stop_reason,flip_motion.level);
                uint64_t start_coop=xbox_timing_read_tsc();
                // Keep the normal 8 ms sleep when there is no second picture.
                int status_coop=x_coop_poll(&xbox_coop_scheduler,flip_motion.pending?2:1);
                ++x_draw_pending.waits;
                x_draw_pending.wait_cycles+=(uint32_t)(xbox_timing_read_tsc()-start_coop);
                if(status_coop==0){
                    ++x_draw_pending.timeouts;
                    if(flip_motion.pending && poll_endpoint_input(&flip_motion,pb_get_vbl_counter()))
                        endpoint_pacing(!x_backend_burst.cancel_request && !x_burst_stop_reason,flip_motion.level);
                    if(x_backend_burst.title)x_live_watch();
                    defer_coop=1;
                }else if(status_coop<0){
                    ++x_draw_pending.errors;
                    (void)xbox_coop_coop_poll(&xbox_coop_scheduler);
                }
            }else if(warming && !xbox_coop_scheduler.paused){
                if(x_coop_poll(&xbox_coop_scheduler,1)<0){
                    warming=0;
                    xbox_coop_scheduler.auto_play=0;
                }
            }else (void)xbox_coop_coop_poll(&xbox_coop_scheduler);
            if (xbox_coop_coop_running(&xbox_coop_scheduler)) {
                int advance_once=0,direct=0;
                if (xbox_coop_scheduler.paused) {
                    if(!audioBoot_audio)audioBoot_audio=GetTickCount();
                    if(runId_run && !audioSaved_audio && GetTickCount()-audioBoot_audio>=10000u){
                        audioSaved_audio=1;
                        snapshotAudio_audio();
                    }
                    if(enabled_replay && (done_replay || error_replay)){
                        stop_view();report_live();saved_run=save_replay();finished_run=1;
                        continue;
                    }
                    if(campaignState.active){sample_check();journal_campaignB(&campaignState);}
                    if(campaignState.active && (campaignState.done || campaignState.error)){
                        stop_view();report_live();
                        if(!drain_qa())failures_campaignB++;
                        saved_run=saveCampaign_campaign();finished_run=1;
                        continue;
                    }
                    if(smoke_run && (route_run.done || route_run.error)){
                        stop_view();report_live();saved_run=saveRoute_run();finished_run=1;
                        continue;
                    }
                    if(filmDone_render){filmResult_render=filmDone_render;report_live();sceneLog_render();continue;}
                    if(sweep_launch && (finished_launch || suite_tour.error || tour_live.error || act_live.error)){
                        stop_view();report_live();save_tour(NULL);continue;
                    }
                    uint64_t parked_gte=xbox_timing_read_tsc();
                    parked_mixer=parked_gte;
                    uint32_t carried_wait_native=0;
                    uint32_t gpu_at_park_live=submit_cycles_live;
                    if(resumed_live){
                        if(enabled_replay)park_replay((unsigned)((parked_gte-resumed_live)/733));else if(smoke_run)park_run((unsigned)((parked_gte-resumed_live)/733));
                        if(cinema_render){
                            unsigned elapsed_session=(unsigned)((parked_gte-resumed_live)/733);
                            workerUs_render+=elapsed_session;
                            if(elapsed_session>peakWorker_session)peakWorker_session=elapsed_session;
                            workerParks_render++;
                        }
                        pending_frame_live.worker+=(uint32_t)(parked_gte-resumed_live);
                        resumed_live=0;
                        ++pending_frame_live.parks;
                    }
                    Xbox_timing_GpuProfile gp;
                    xbox_coop_safe_yield_count=xbox_coop_scheduler.yielded_count;
                    /* Only take the worker's 64-bit snapshot at an actual
                       cooperative VSync park (no concurrent 32-bit read). */
                    gp=xbox_timing_gpu_profile_snapshot();
                    /* Worker is safely stopped at a cooperative VSync.
                     * Consume precisely once per yield, BEFORE resume.
                     * Never access the guest recorder concurrently.
                     */
                    if(x_capture_capture_yield!=xbox_coop_safe_yield_count){
                        if(timingPause_pause && enteredPause_pause)
                            guestMs_pause=GetTickCount()-startTick_pause;
                        if(game_world)park_world();
                        if(combined_render && cinema_render && filmStep_render==4){
                            int ready=bridge_render(title_word(0x800757d8),title_word(0x8007596c),
                                (int32_t)title_word(0x80075864),levelDraw_match,terrainFrames_world,triangles_match);
                            if(ready){
                                filmDone_render=ready>0?1:2;
                                if(ready<0)report_live();
                                sceneLog_render();
                                if(ready<0){filmResult_render=2;continue;}
                                filmDone_render=cinema_render=0;
                                launch_launch(Both_mode);
                                boot_level_live=0; // Already in gameplay. Warp on the next update.
                                firstWarp_render=1;
                            }
                        }
                        if(sweep_launch && suite_tour.error){stop_view();report_live();save_tour(NULL);continue;}
                        if(sweep_launch)startDraw_match=submitted_match;
                        if(auto_scene){
                            if(!pending_phase)monitor_scene();
                            if(report_scene.done && benchmarkMode==Both_mode)handoff_phase();
                            if(report_scene.done)continue;
                        }
                        if(request_camera && title_word(0x8007596c)==10 && title_word(0x800757d8)==0 &&
                           title_word(0x800785ac) && ++frames_camera>=16){
                            if(busy_wait())continue;
                            stop_view();
                            for(unsigned a=0;a<3;a++)eye_camera[a]=(int32_t)title_word(0x80076df8+4*a);
                            active_camera=prepare_terrain(memory.ram);
                            continue;
                        }
                        X_capture_CaptureStatus cs=xbox_capture_capture_status();
                        if(suite_tour.stage)lab_mode=suite_tour.stage==STRESS_tour;
                        lab_original=cs.count;
                        if(lab_mode && !warming && x_backend_burst.title && x_backend_burst.state==X_backend_RUNNING)
                            lab_prepare(&cs);
                        worldOnlyFrame_scene=worldOnly_scene(worldSkipped_world!=lastWorld_scene,
                            game_world && frozen_world && enabled_world && !warming && x_backend_burst.title &&
                            x_backend_burst.state==X_backend_RUNNING && resident_world(),cs.count,cs.bad_pointer,cs.dropped);
                        lastWorld_scene=worldSkipped_world;
                        if(worldOnlyFrame_scene)nativeOnly_scene++;
                        if(cs.count || worldOnlyFrame_scene)lastNativePage_scene=worldOnlyFrame_scene;
                        x_capture_capture_records=cs.count;
                        x_burst_blend_packets=cs.blend_packets;
                        x_burst_capture_drops=cs.dropped;
                        x_burst_capture_bad=cs.bad_pointer;
                        suppressed_live=0;
                        filter_live=dbg_layers_live && x_backend_burst.title && !title_word(0x800757d8u) && !title_word(0x80075714u);
                        wide_capture_live=select_view_live(active_wide_live,&last_snapshot_live,x_live.pause_snapshots,cs.count,game_world && frozen_world && cleanFrame_pause);
                        wide_snapshots_live+=wide_capture_live;
                        if(hasScene_scene){
                            unsigned scene_pacing=title_word(0x800757d8u);
                            const Camera_motion *pose_native=&precision_live.motion.pose;
                            unsigned row=row_native(scene_pacing,scene_pacing==8?title_word(0x80077058u):0);
                            motion_stats_motion.row=row;
                            ++motion_stats_motion.by[row].captures;
                            menu_overlay_precision=menu_pad(scene_pacing) && (picker_live.open || debug_live.open);
                            int eligible=!(uncappedBenchmark && fast_stream) && !lab_mode && align_live && !warming &&
                                x_backend_burst.title && x_backend_burst.state==X_backend_RUNNING &&
                                !wide_capture_live && (menu_overlay_precision || (!dbg_layers_live && !debug_live.active &&
                                !debug_live.open && !debug_live.hud && !picker_live.open)) &&
                                !picker_live.pending && !probes_probes &&
                                !cs.bad_pointer && !cs.dropped && cs.count<=X_capture_MAX_RECORDS &&
                                phase_render(scene_pacing) && scene_pacing==precision_live.motion.pose.state &&
                                !title_word(0x80075714u) &&
                                precision_live.motion.pose.level==current_level_render(scene_pacing);
                            /* If the next guest draw is early, build into the
                             * other fenced page while the first image scans out. */
                            if(flip_motion.pending)
                                endpoint_pacing(eligible && scene_pacing==flip_motion.state && !x_backend_burst.cancel_request &&
                                    !x_burst_stop_reason && pose_native->page==flip_motion.page &&
                                    pose_native->serial-motion_stats_motion.last_serial==1,
                                    current_level_render(scene_pacing));
                            if(enabled_motion && eligible && !scene_pacing && pace_live.armed && !due_input(1,1,x_live_held,pb_get_vbl_counter(),pace_live.last)){
                                ++motion_stats_motion.budget;
                                eligible=0;
                            }
                            if(enabled_motion && precision_live.motion.pose_off_native)eligible=0;
                            motion_stats_motion.by[row].eligible+=eligible && enabled_motion;
                            prepare_motion(pose_native,!eligible?DISARM_pad:
                                enabled_motion?INTERPOLATE_pad:REMEMBER_pad);
                            // Recheck the deadline after pose preparation
                            // before texture discovery can span the next vblank.
                            if(flip_motion.pending && eligible && reserve_native(&flip_motion,pose_native,
                               title_word(0x800756ccu),motion_stats_motion.last_serial) &&
                               pb_get_vbl_counter()!=flip_motion.tick)
                                endpoint_pacing(1,pose_native->level);
                            uint64_t begin_profile=profile_profile?xbox_timing_read_tsc():0;
                            x_capture_capture_ok=xbox_gpu_gpu_capture_frame(cs.count);
                            if(game_world && frozen_world && x_capture_capture_ok && !xbox_gpu_gpu_stats().vertices)
                                worldOnlyFrame_scene=lastNativePage_scene=1;
                            if(profile_profile)capture_profile+=(unsigned)(xbox_timing_read_tsc()-begin_profile);
                            if(x_live_drawn)++motion_stats_motion.by[row].split;
                            if(flip_motion.pending){
                                unsigned ends=motion_stats_motion.ends;
                                uint64_t t=xbox_timing_read_tsc();
                                if(x_capture_capture_ok && !x_live_drawn && eligible){
                                    /* At most the remainder of tick zero, within
                                     * an established two-refresh interval. */
                                    if(reserve_native(&flip_motion,pose_native,title_word(0x800756ccu),
                                                  motion_stats_motion.last_serial) &&
                                       pb_get_vbl_counter()==flip_motion.tick){
                                        pb_wait_for_vbl();
                                        carried_wait_native=(uint32_t)(xbox_timing_read_tsc()-t);
                                        ++motion_stats_motion.prewait;
                                        motion_stats_motion.prewait_us+=carried_wait_native/733;
                                        pending_frame_live.vbl+=carried_wait_native;
                                        ++pending_frame_live.waits;
                                    }
                                    endpoint_pacing(1,pose_native->level);
                                }
                                if(flip_motion.pending){++motion_stats_motion.lost;flip_motion.pending=0;}
                                motion_stats_motion.overlap+=motion_stats_motion.ends-ends;
                                motion_stats_motion.overlap_us+=((uint32_t)(xbox_timing_read_tsc()-t)-carried_wait_native)/733;
                            }
                        }
                        if(x_backend_burst.state==X_backend_IDLE && cs.count && x_blend_count<256u){
                            Xbox_gpu_GpuStats f=xbox_gpu_gpu_stats();
                            x_blend_log[x_blend_count++]=(X_blend_Frame){xbox_coop_safe_yield_count,cs.count,
                                x_burst_blend_packets,f.fade_count,f.alpha_skipped,f.fade_rgb,0};
                        }
                        /* Keep TITLE records available to the stop report through
                         * validation and submission. Reset before any resume. */
                        if(!warming && (!x_backend_burst.title || x_backend_burst.state!=X_backend_RUNNING))
                            xbox_capture_capture_reset();
                        x_capture_capture_yield=xbox_coop_safe_yield_count;
                    }
                    (void)xbox_timing_timing_park(&xbox_timing_perf,GetTickCount(),
                        xbox_coop_safe_yield_count,gp.cycles,gp.calls,
                        xbox_write_gpu_accepted());
                    if(x_wrapped_profile_last_yield!=xbox_coop_safe_yield_count){
                        Xbox_wrapped_Profile current=xbox_wrapped_profiler_snapshot();
                        x_wrapped_profile_delta=xbox_wrapped_profiler_difference(current,x_wrapped_profile_prev);
                        x_wrapped_profile_prev=current;
                        x_wrapped_profile_last_yield=xbox_coop_safe_yield_count;
                    }
                    if(x_backend_burst.state==X_backend_RUNNING &&
                       x_backend_burst.last_yield!=xbox_coop_safe_yield_count){
                        Xbox_backend_SkipStats ss=xbox_backend_skip_snapshot();
                        Xbox_gpu_GpuStats g=xbox_gpu_gpu_stats();
                        X_backend_Sample s;
                        /* Commit both retained buffers before the final timestamp and hash. */
                        if(x_backend_burst.limit==X_sample_CAP && x_capture_capture_records &&
                           !x_backend_burst.title && x_backend_burst.count+1u==X_sample_CAP)x_live_finish();
                        DWORD now=GetTickCount();
                        uint64_t end_live=xbox_timing_read_tsc();
                        pending_frame_live.capture+=(uint32_t)(end_live-parked_gte)-carried_wait_native;
                        pending_frame_live.stream+=submit_cycles_live-gpu_at_park_live;
                        uint64_t work_tenths;
                        /* Guest is parked; disarm before reading any snapshots. */
                        xbox_backend_skip_set(0);
                        x_textured_fast=x_wait_fast=x_raster_fast=x105_fast=x_gte_fast=x_gte_profile=x_scan_fast=0; x_worker_enabled=0; xbox_direct_direct_set(0); xbox_math_scalar_set(0); xbox_range_range_set(0); x_counter_mode=X_counter_IDLE; xbox_checked_memory_fast_set(0u);
                        if(x_backend_burst.limit==X_sample_CAP && !hasScene_scene){
                            /* Validate before considering a front-buffer hold. */
                            x_burst_stop_reason=x_frame_empty(&x_backend_burst,xbox_coop_safe_yield_count,
                                xbox_write_gpu_accepted(),x_burst_capture_drops || x_burst_capture_bad ||
                                x_wrapped_profile_delta.calls[X_wrapped_CAPTURE] || !g.ready || (!g.vertices && !lastNativePage_scene),
                                x_draw_pending.errors,xbox_timing_perf.work_last_ms,
                                (uint32_t)(now-x_burst_last_park_ms));
                            if(x_burst_stop_reason)x_backend_cancel(&x_backend_burst);
                            x_wait_boundary=xbox_timing_read_tsc();
                        }else if(x_backend_burst.limit==X_sample_CAP &&
                                 (!x_capture_capture_ok || !g.ready || (!g.vertices && !worldOnlyFrame_scene) ||
                                  x_burst_capture_drops || x_burst_capture_bad ||
                                  g.packets!=x_capture_capture_records ||
                                  xbox_write_gpu_accepted()-x_backend_burst.accepted_at_frame!=lab_original)){
                            x_burst_stop_reason=1;
                            x_backend_cancel(&x_backend_burst);
                        }else{
                            memset(&s,0,sizeof(s));
                            s.yielded=xbox_coop_safe_yield_count;
                            s.fast_tri=x_scan_fast_triangles;
                            s.wide_tri=x_scan_wide_triangles;
                            s.fast_samples=x_scan_fast_samples;
                            /* Count direct hits once in logical workload totals. Leave
                             * checks as the raw adapter count for independent comparison. */
                            s.ram_hits=x_direct_ram_hits;
                            s.module_hits=x_direct_module_hits;
                            s.checked_calls=xbox_checked_guest_snapshot()->total_checked_calls+
                                s.ram_hits+s.module_hits+x_gte_scratch+x_gte_prim;
                            s.checks=x_gte_scratch+x_gte_prim+xbox_debug_checked_count()-x_range_start_checks;
                            s.scalars=x_wait_scratch+x_wait_prim+xbox_math_scalar_calls()-x_math_start_scalars+s.ram_hits+s.module_hits;
                            s.work_ms=xbox_timing_perf.work_last_ms;
                            s.gp0_tenths=xbox_timing_perf.draw_last_tenths_ms;
                            s.fps_x100=xbox_timing_perf.fps_x100;
                            s.vertices=g.vertices;s.textured=g.valid_textured;
                            s.packets=g.packets;s.decode_ms=g.decode_ms;
                            s.atlas_ms=g.atlas_ms;s.submit_ms=x_backend_gpu_submit_ms;
                            s.blend_packets=x_burst_blend_packets;
                            s.capture_drops=x_burst_capture_drops;
                            s.capture_bad_pointers=x_burst_capture_bad;
                            s.gpu_missing_textures=g.missing_textures;
                            s.wall_ms=(uint32_t)(now-x_burst_last_park_ms);
                            x_burst_last_park_ms=now;
                            x_wait_boundary=xbox_timing_read_tsc();
                            x_wait_pending.capture=(uint32_t)(x_wait_boundary-parked_gte);
                            work_tenths=(uint64_t)s.work_ms*10u;
                            s.non_gp0_tenths_ms=(work_tenths>s.gp0_tenths)?
                                (uint32_t)(work_tenths-s.gp0_tenths):0u;
                            if(x_backend_record(&x_backend_burst,s,ss.packets)){
                                x_health_rows[x_backend_burst.count-1u]=x_health_health(g,hasScene_scene && x_capture_capture_ok);
                                if(x_backend_burst.title){
                                    title_record(&s,&x_health_rows[x_backend_burst.count-1u]);
                                    if(title_count)finish_hot_live(&title_rows[(title_count-1)%X_live_HISTORY],title_count);
                                    if(title_count){
                                        const TitleRow *row=&title_rows[(title_count-1)%X_live_HISTORY];
                                        lab_log(row,g);record_route(row);record_tour(row);
                                        active_mixer=0;excluded_mixer=0;
                                        if(suite_tour.stage==STRESS_tour && lab_count==TOTAL)suite_tour.lab_done=1;
                                        manual_frame_live(row);
                                        if(!actions_enabled_live)feedback_live(row,detail_choice_live);
                                        tour_hidden_live=g.hidden_vertices;
                                        if(actions_enabled_live && !benchmarkRoute.selected)benchmark_frame_live(row,title_count,x_health_rows[x_backend_burst.count-1u].hardware_tick);
                                        close_frame_live(end_live,submit_cycles_live,title_count,row->game_state,s.wall_ms,
                                            !row->demo_mode && row->game_state!=13);
                                    }
                                }
                                x_backend_burst.accepted_at_frame=x_health_rows[x_backend_burst.count-1u].accepted;
                                x_worker_park(&x_worker_rows[x_backend_burst.count-1u]);
                                x_wait_pending.scratch=x_wait_scratch;
                                x_wait_pending.prim=x_wait_prim;
                                x_wait_pending.texels=x_wait_texels;
                                x_wait_pending.clear=x_wait_clear;
                                x_wait_rows[x_backend_burst.count-1u]=x_wait_pending;
                                x_draw_rows[x_backend_burst.count-1u]=x_draw_pending;
                                x_gte_rows[x_backend_burst.count-1u]=(X_gte_Row){x_gte_gte,x_gte_scratch,x_gte_prim,
                                    s.checks-x_gte_scratch-x_gte_prim,(uint32_t)(parked_gte-x_gte_begin),x105_hits,x_raster_samples,x_raster_live};
                                x_wrapped_detail[x_backend_burst.count-1u]=xbox_wrapped_profile_interval(
                                    s.work_ms,s.gp0_tenths,x_wrapped_profile_delta);
                            }
                            if(!x_capture_capture_ok || !g.ready ||
                               !hasScene_scene || (!g.vertices && !worldOnlyFrame_scene) ||
                               x_burst_capture_drops || x_burst_capture_bad){
                                x_burst_stop_reason=1;
                                x_backend_burst.state=X_backend_CANCELLED;
                            } else if(g.alloc_fail || g.overflow ||
                                      g.invalid || g.missing_textures){
                                x_burst_stop_reason=2;
                                x_backend_burst.state=X_backend_CANCELLED;
                            } else if(x_backend_burst.limit==X_sample_CAP && x_draw_pending.errors){
                                x_burst_stop_reason=8;
                                x_backend_burst.state=X_backend_CANCELLED;
                            } else if(s.work_ms>3000u || s.wall_ms>5000u){
                                /* This is a VSync-bound guard, NOT a mid-frame timeout. */
                                x_burst_stop_reason=3;
                                x_backend_burst.state=X_backend_CANCELLED;
                            } else if(x_backend_burst.state==X_backend_CANCELLED){
                                x_burst_stop_reason=4;
                            }
                        }
                        if(benchmarkRoute.selected && (benchmarkRoute.error || benchmarkRoute.done) && x_backend_burst.state==X_backend_RUNNING){
                            x_burst_stop_reason=4;x_backend_burst.state=X_backend_CANCELLED;
                        }
                        if(lab_mode && ((!suite_tour.stage && lab_count==TOTAL) || lab_error) && x_backend_burst.state==X_backend_RUNNING){
                            x_burst_stop_reason=4;x_backend_burst.state=X_backend_CANCELLED;
                        }
                        if(actions_enabled_live && ((act_live.done && !suite_tour.stage) || suite_tour.error || act_live.error || tour_live.error || (detail_run_live==2 && tour_live.done)) && x_backend_burst.state==X_backend_RUNNING){
                            x_burst_stop_reason=4;
                            x_backend_burst.state=X_backend_CANCELLED;
                        }
                        /* Only the row sequence must remain representable. */
                        if(x_backend_burst.title && x_backend_burst.state==X_backend_RUNNING && title_count>=X_live_ROW_LIMIT)
                            x_backend_burst.state=X_backend_DONE;
                        if(x_backend_burst.state!=X_backend_RUNNING){
                            xbox_checked_guest_enable(0);
                            xbox_coop_scheduler.auto_play=0;
                            if(!x_backend_csv_status)x_sample_save();
                        }
                    }
                }
                if (b[SDL_CONTROLLER_BUTTON_START] && b[SDL_CONTROLLER_BUTTON_BACK]) {
                    DWORD now=GetTickCount();
                    if (!reboot_start) reboot_start=now;
                    if ((DWORD)(now-reboot_start)>=1500u)
                        {stop_view();HalReturnToFirmware(HalRebootRoutine);}
                } else reboot_start=0;
                if(diagnostics_session && warming && b[SDL_CONTROLLER_BUTTON_BACK]){
                    boot_save();
                    if(xbox_coop_scheduler.paused)xbox_capture_capture_reset();
                    warming=0;
                    xbox_coop_scheduler.auto_play=0;
                }
                if(warming && !xbox_coop_scheduler.paused)continue;
                if(warming && boot_title(&x_backend_burst,&x_math_seek,xbox_coop_scheduler.paused,
                                         x_capture_capture_records || x_burst_capture_drops || x_burst_capture_bad)){
                    direct=1;
                    x_live_auto_park=xbox_coop_safe_yield_count;
                    warming=0;
                    x_capture_preview=0;
                    xbox_coop_scheduler.auto_play=0;
                    xbox_coop_hud=1;
                }
                if(!warming && !direct){
                    int stop_key=x_backend_burst.title?SDL_CONTROLLER_BUTTON_BACK:SDL_CONTROLLER_BUTTON_B;
                    if (diagnostics_session && b[stop_key] && !old[stop_key] &&
                        !(x_backend_burst.title && b[SDL_CONTROLLER_BUTTON_START])){
                        xbox_coop_scheduler.auto_play=0;
                        if(x_backend_burst.state==X_backend_IDLE)x_blend_request=1;
                        if(xbox_coop_scheduler.paused && x_backend_burst.state==X_backend_RUNNING){
                            xbox_backend_skip_set(0);
                            x_textured_fast=x_wait_fast=x_raster_fast=x105_fast=x_gte_fast=x_gte_profile=x_scan_fast=0; x_worker_enabled=0; xbox_direct_direct_set(0); xbox_math_scalar_set(0); xbox_range_range_set(0); x_counter_mode=X_counter_IDLE; xbox_checked_memory_fast_set(0u);
                            x_backend_cancel(&x_backend_burst);
                            xbox_checked_guest_enable(0);
                            x_burst_stop_reason=4;
                            if(!x_backend_csv_status)x_sample_save();
                        } else x_backend_request_cancel(&x_backend_burst);
                        x_math_seek.active=0;
                    }
                    if(x_backend_burst.state!=X_backend_ARMED && x_backend_burst.state!=X_backend_RUNNING && b[SDL_CONTROLLER_BUTTON_X] && !old[SDL_CONTROLLER_BUTTON_X])
                        xbox_coop_hud ^= 1;
                    int select_filter=x_backend_burst.state==X_backend_ARMED && !x_math_seek.active &&
                                      x_backend_burst.mode==X_backend_SKIP;
                    if(xbox_coop_scheduler.paused && (select_filter ||
                       (x_backend_burst.state==X_backend_DONE && x_backend_burst.limit==X_sample_CAP)) &&
                       b[SDL_CONTROLLER_BUTTON_DPAD_RIGHT] &&
                       !old[SDL_CONTROLLER_BUTTON_DPAD_RIGHT])x_live_point^=1;
                    if(x_backend_burst.state==X_backend_IDLE && xbox_coop_scheduler.paused){
                        if(b[SDL_CONTROLLER_BUTTON_DPAD_LEFT] &&
                           !old[SDL_CONTROLLER_BUTTON_DPAD_LEFT] &&
                           xbox_gpu_gpu_stats().ready){
                            (void)x_backend_arm(&x_backend_burst,X_backend_BASE);
                            x_capture_preview=0;xbox_coop_scheduler.auto_play=0;xbox_coop_hud=1;
                        }
                        if(b[SDL_CONTROLLER_BUTTON_DPAD_DOWN] &&
                           !old[SDL_CONTROLLER_BUTTON_DPAD_DOWN] &&
                           xbox_gpu_gpu_stats().ready){
                            (void)x_backend_arm(&x_backend_burst,X_backend_SKIP);
                            x_capture_preview=0;xbox_coop_scheduler.auto_play=0;xbox_coop_hud=1;
                        }
                    }
                    if(x_backend_burst.state==X_backend_IDLE){
                        if(b[SDL_CONTROLLER_BUTTON_A] && !old[SDL_CONTROLLER_BUTTON_A])
                            xbox_coop_scheduler.auto_play^=1;
                        if(b[SDL_CONTROLLER_BUTTON_DPAD_UP] &&
                           !old[SDL_CONTROLLER_BUTTON_DPAD_UP])x_capture_preview^=1;
                    }
                    if(x_backend_burst.state==X_backend_ARMED && !x_math_seek.active &&
                       ((b[SDL_CONTROLLER_BUTTON_X] && !old[SDL_CONTROLLER_BUTTON_X]) ||
                        (b[SDL_CONTROLLER_BUTTON_START] && !old[SDL_CONTROLLER_BUTTON_START] &&
                         !b[SDL_CONTROLLER_BUTTON_BACK])) && x_sample_flight(&x_backend_burst)){
                        x_backend_burst.title=!b[SDL_CONTROLLER_BUTTON_X];
                        x_math_seek=(X_math_Seek){.active=1};
                    }
                    if(x_backend_burst.state==X_backend_ARMED && !x_math_seek.active &&
                       b[SDL_CONTROLLER_BUTTON_A] && !old[SDL_CONTROLLER_BUTTON_A] &&
                       x_health_extend(&x_backend_burst))
                        x_math_seek=(X_math_Seek){.active=1};
                    if (b[SDL_CONTROLLER_BUTTON_Y] && !old[SDL_CONTROLLER_BUTTON_Y]) {
                        if (x_backend_burst.state==X_backend_IDLE) advance_once=1;
                        if (x_backend_burst.state==X_backend_ARMED && !x_math_seek.active)
                            x_math_seek=(X_math_Seek){.active=1};
                    }
                }
                if (x_backend_burst.state==X_backend_ARMED && (direct || x_math_seek.active) &&
                    xbox_coop_scheduler.paused) {
                    Xbox_gpu_GpuStats g=xbox_gpu_gpu_stats();
                    int clean=hasScene_scene && x_capture_capture_ok && g.ready &&
                        !x_burst_capture_drops && !x_burst_capture_bad && !g.alloc_fail &&
                        !g.overflow && !g.invalid && !g.missing_textures;
                    if(direct && (g.packets!=x_capture_capture_records || g.unsupported))clean=0;
                    int found=direct?(clean?1:-1):x_math_scan(&x_math_seek,xbox_coop_safe_yield_count,clean,
                        g.vertices,g.valid_textured,g.packets,x_burst_blend_packets);
                    if(found<0){
                        x_burst_stop_reason=direct?1:5;
                        x_backend_cancel(&x_backend_burst);
                        if(direct)x_sample_save();
                    } else if(!found){
                        advance_once=1;
                    } else if(x_backend_begin(&x_backend_burst,xbox_coop_safe_yield_count)){
                        x_backend_burst.accepted_at_frame=xbox_write_gpu_accepted();
                        title_pad.active=x_backend_burst.title;
                        x_sample_select_budget(x_backend_burst.title?2u:(x_backend_burst.limit==X_sample_CAP));
                        x_capture_preview=1;
                        xbox_coop_hud=1;
                        x_burst_stop_reason=0;
                        xbox_checked_guest_reset();
                        x_range_start_checks=xbox_debug_checked_count();
                        x_math_start_scalars=xbox_math_scalar_calls();
                        x_direct_ram_hits=x_direct_module_hits=0;
                        x_worker_begin();
                        x_wait_scratch=x_wait_prim=x105_hits=x_gte_scratch=x_gte_prim=0;
                        x_scan_start_hash=x_scan_vram_hash();
                        if(x_backend_burst.limit==X_sample_CAP){
                            x_live_spill_enable(x_backend_burst.title);
                            last_snapshot_live=wide_capture_live=wide_snapshots_live=0;
                            if(x_backend_burst.title)x_live_title_start();else x_live_start();
                            x_live_cache=1;
                        }
                        x_scan_fast_triangles=x_scan_wide_triangles=x_scan_fast_samples=0;
                        x_burst_last_park_ms=GetTickCount(); x_wait_boundary=xbox_timing_read_tsc();
                        xbox_coop_scheduler.auto_play=1;
                    }
                }
                for (i=0;i<SDL_CONTROLLER_BUTTON_MAX;++i) old[i]=b[i];
                /* Timeout: controls and button history above are still serviced.
                 * Keep the current front buffer until a new park is observed. */
                if(defer_coop)continue;
                uint64_t waitStart=xbox_timing_read_tsc();
                unsigned route=0,splitOK=0,holds_live=0;
                if(x_live_drawn){
                    Xbox_gpu_GpuStats done=xbox_gpu_gpu_stats();
                    splitOK=split_ready_live(done.ready,done.batches,done.packets,x_capture_capture_records,
                        X_capture_MAX_RECORDS,done.invalid|done.overflow|done.alloc_fail|done.unsupported|
                        done.missing_textures|x_live_render_failed);
                }
                if(!warming && x_backend_burst.title && x_backend_burst.state==X_backend_RUNNING &&
                   xbox_coop_scheduler.paused && x_capture_preview && hasScene_scene && x_capture_capture_ok &&
                   (!x_live_drawn || splitOK) && title_count){
                    const TitleRow *last=&title_rows[(title_count-1)%X_live_HISTORY];
                    route=flyby_live(last->game_state,last->demo_mode,last->mode,last->step,last->frame_step)?3:
                        route_live(last->game_state,last->demo_mode,
                        last->game_state==14?title_word(0x8007566cu):0);
                    if(last->game_state==12 && balloon_live(last->game_state,last->demo_mode,title_word(0x800777e8u)))route=1;
                    if(!route)route=secondary_live(last->game_state,last->demo_mode,last->frame_step);
                    if(last->game_state==15 && scrolling_live(last->game_state,last->demo_mode,title_word(0x80075704u)))route=6;
                    holds_live=last->holds;
                }
                int hold_live=!warming && x_live_hold(&x_backend_burst,xbox_coop_scheduler.paused,
                    xbox_coop_scheduler.auto_play,x_capture_preview,hasScene_scene,x_burst_stop_reason);
                /* Do not consult guest state outside the validated semaphore park.
                 * Keep the previous flip only within the same eligible scene. */
                int flyHold_live=hold_live && x_backend_burst.title && flyPace_live.armed &&
                    !x_live_drawn && !x_live_render_failed &&
                    flyby_live(title_word(0x800757d8u),title_word(0x80075714u),
                        title_word(0x80078d78u),title_word(0x80078d88u),title_word(0x800756ccu));
                unsigned heldRoute_live=flyHold_live?3:0;
                if(hold_live && x_backend_burst.title && !x_live_drawn && !x_live_render_failed &&
                   (pace_live.armed || menuPace_live.armed || rescuePace_live.armed || creditsPace_live.armed)){
                    unsigned state=title_word(0x800757d8u),demo=title_word(0x80075714u);
                    heldRoute_live=(route_live(state,demo,0)==1 || (state==12 && balloon_live(state,demo,title_word(0x800777e8u))))?1:secondary_live(state,demo,title_word(0x800756ccu));
                    if(state==15 && scrolling_live(state,demo,title_word(0x80075704u)))heldRoute_live=6;
                }
                X_live_Pace *pacing=presentation_live(&pace_live,&intro_live,&flyPace_live,
                    &menuPace_live,&rescuePace_live,&creditsPace_live,heldRoute_live?heldRoute_live:route);
                if(flyHold_live)++flyHolds_live;
                uint32_t tick_live=pb_get_vbl_counter();
                // The worker still receives each cooperative yield. Only
                // remove display pacing credit while entering native pause.
                int opening_pause=timingPause_pause && !warming && !x_live_drawn &&
                    xbox_coop_scheduler.paused && x_backend_burst.state==X_backend_RUNNING &&
                    game_world && enabled_world && !sweep_launch && !auto_scene &&
                    (DWORD)(GetTickCount()-startTick_pause)<180u &&
                    (armPause_pause || pauseQueued_pause || enteredPause_pause || guestMs_pause);
                int show_motion=0;
                /* Do not arm or spend any guest timing credit for an extra
                 * picture. Some two-refresh scenes have no pacing route. */
                if(!opening_pause && !armPause_pause && !x_live_drawn && ready_motion() && x_backend_burst.title && !warming &&
                   x_backend_burst.state==X_backend_RUNNING && xbox_coop_scheduler.paused &&
                   x_capture_preview && hasScene_scene && x_capture_capture_ok){
                    const Camera_motion *pose=&precision_live.motion.pose;
                    int due=pose->state?cadence_render(&motion_stats_motion,pose,tick_live,holds_live):
                        (route==1 && due_input(route,pacing->armed,holds_live,tick_live,pacing->last));
                    if(!due){
                        ++motion_stats_motion.cadence;
                        ++motion_stats_motion.by[motion_stats_motion.row].cadence;
                    }else show_motion=1;
                }
                int due_live=x_live_due(pacing,tick_live,eligible_live(route,holds_live));
                int late_live=overlap_live(pacing,tick_live,route,x_live_drawn) && !busy_wait();
                uint32_t late_cycles_live=0;
                /* Only parked suite views can bypass refresh pacing. The
                 * worker uses the guest wait counter throughout these passes. */
                int raw_stream=xbox_coop_scheduler.paused && fast_stream && !x_burst_stop_reason &&
                    x_backend_burst.state==X_backend_RUNNING && !suite_tour.error;
                if(raw_stream || opening_pause){
                    late_live=show_motion=0;
                    // VSync(-1) reads elapsed wall time. Allow the first empty
                    // park to deliver Start immediately, then pay one hardware
                    // refresh for each repeated guest wait until a draw arrives.
                    if(!raw_stream && !hasScene_scene && x_backend_burst.empty_streak>=2u){
                        ++pending_frame_live.waits;
                        pb_wait_for_vbl();
                    }
                }else if(hold_live && paid_hold_live(&refresh_live,heldRoute_live,x_backend_burst.empty_streak)){
                    ++refresh_live.reused;
                }else if(hold_live && heldRoute_live==1 && pacing->armed && align_live &&
                         !title_word(0x800757d8u) && !title_word(0x80075714u) &&
                         elapsed_texture(&refresh_live,pacing->last,tick_live,published_live,x_backend_burst.empty_streak) &&
                         !busy_wait()){
                    ++elapsed_holds_texture;
                    two_ticks_view+=tick_live-pacing->last==2u;
                }else if(flyHold_live && hold_elapsed_live(pacing,x_backend_burst.empty_streak,tick_live) && !busy_wait()){
                    ++flyElapsed_live;
                }else if(due_live && !busy_wait()){
                    if(route==3 && holds_live)++flyDue_live;
                    if(route==1 && holds_live)++gameDue_live;
                    if(splitOK)++splitDue_live;
                    ++pacing->elapsed;
                }else if(late_live){
                    ++pacing->late;
                }else{
                    /* Record the first actual empty wait reason per frame.
                     * Only sample existing decision inputs, with no extra GPU query. */
                    if(hold_live && !x_live_drawn && !empty_reason_view){
                        empty_reason_view=(heldRoute_live!=1 || !pacing->armed || !align_live ||
                            !refresh_live.live || x_backend_burst.empty_streak!=1)?1:
                            tick_live==pacing->last?2:
                            published_live!=pacing->last || refresh_live.hardware!=pacing->last?3:
                            tick_live-pacing->last>2u?4:5;
                    }
                    ++pending_frame_live.waits;
                    pending_frame_live.busy+=due_live!=0;
                    if(splitOK && route){++splitWait_live;splitBusy_live+=due_live;}
                    if(route){++pacing->waits;pacing->busy+=due_live;}
                    pb_wait_for_vbl();
                }
                /* A previous endpoint can still be draining at the start
                 * of a normal VBlank wait. Check the GPU at use time. */
                if(show_motion && busy_wait()){
                    ++motion_stats_motion.gpu;
                    ++motion_stats_motion.by[motion_stats_motion.row].gpu;
                    show_motion=0;
                }
                if(!hold_live && flip_motion.pending){
                    ++motion_stats_motion.lost;
                    flip_motion.pending=0;
                }
                if(!late_live && !heldRoute_live)pacing->armed=0;
                uint32_t vbl_wait=(uint32_t)(xbox_timing_read_tsc()-waitStart);
                uint64_t scene_draw,format_draw,drawStart;
                pending_frame_live.vbl+=vbl_wait;
                /* This clock boundary can include the previous presentation
                 * and the next empty park. Do not change the wait decision. */
                if(hold_live && !x_live_drawn)empty_vbl_frame+=vbl_wait;
                uint32_t finish_wait,compact_draw;
                if(warming){
                    /* Logos are image uploads, not GP0 polygons. Never scale
                     * them through the CPU presenter. Hold between uploads. */
                    unsigned sent=0;
                    DWORD began=GetTickCount();
                    if(x_live_uploads!=boot_upload){
                        pb_reset();pb_target_back_buffer();
                        /* The widescreen logo leaves both sides uncovered.
                         * Each backbuffer can still contain dashboard pixels. */
                        if(requested_live)pb_fill(0,0,pb_back_buffer_width(),pb_back_buffer_height(),0xff000000u);
                        pb_erase_depth_stencil_buffer(0,0,pb_back_buffer_width(),pb_back_buffer_height());
                        sent=x_live_present_logo();
                        if(sent){
                            while(pb_finished()){}
                            boot_upload=x_live_uploads;
                        }else{
                            warming=0;xbox_coop_scheduler.auto_play=0;
                            x_burst_stop_reason=2;
                        }
                    }
                    boot_sample(sent,GetTickCount()-began);
                    xbox_capture_capture_reset();
                    if(!warming)boot_save();
                    finish_wait=compact_draw=x_backend_gpu_submit_ms=0;
                    scene_draw=format_draw=drawStart=waitStart;
                }else if(opening_pause && pauseQueued_pause && !raw_stream && !hold_live &&
                         hasScene_scene && x_capture_capture_ok && frozen_world && !cleanFrame_pause &&
                         !precision_live.motion.pose.state && savedPauseLevel_pause()==camera_world.level &&
                         camera_world.level && (DWORD)(GetTickCount()-startTick_pause)<100u){
                    // Keep exactly the frame whose pre-HUD pixels were saved.
                    finish_wait=compact_draw=x_backend_gpu_submit_ms=0;
                    scene_draw=format_draw=drawStart=waitStart;
                }else if(!raw_stream && !hold_live && !x_live_drawn && x_capture_preview &&
                         hasScene_scene && x_capture_capture_ok && holdCapture_pause()){
                    finish_wait=compact_draw=x_backend_gpu_submit_ms=0;
                    scene_draw=format_draw=drawStart=waitStart;
                }else if(raw_stream && fast_stream==2 && !hold_live && !x_live_drawn){
                    /* CPU pass retains guest execution and packet conversion. */
                    finish_wait=compact_draw=x_backend_gpu_submit_ms=0;
                    scene_draw=format_draw=drawStart=waitStart;
                }else if(hold_live){
                    if(flip_motion.pending){
                        int valid=phase_render(flip_motion.state) && x_backend_burst.empty_streak==1 &&
                            title_word(0x800757d8u)==flip_motion.state && !title_word(0x80075714u);
                        endpoint_pacing(valid,current_level_render(flip_motion.state));
                    }
                    ++x_live_held;
                    ++x_live_hold_total;
                    x_live_wait_cycles+=vbl_wait;
                    finish_wait=x_backend_gpu_submit_ms=0;
                    scene_draw=format_draw=drawStart=waitStart;
                    compact_draw=x_coop_compact(x_backend_burst.state,x_backend_burst.mode,xbox_coop_hud);
                }else{
                    scene_draw=xbox_timing_read_tsc();
                    if(!x_live_drawn){
                        if(!writable_render()){
                            x_live_note("front_timeout",x_capture_capture_records,0);
                            x_burst_stop_reason=2;x_live_render_failed=1;
                            xbox_coop_scheduler.auto_play=0;
                            x_backend_request_cancel(&x_backend_burst);
                            continue;
                        }
                        pb_reset();pb_target_back_buffer();
                    }
                    /* Never mix CPU writes and GPU drawing on the same backbuffer.
                     * The old CPU path below runs only when GPU preview is off.
                     */
                    if (x_capture_preview && xbox_gpu_gpu_stats().ready) {
                        if(!x_live_drawn){
                            pb_fill(0,0,pb_back_buffer_width(),pb_back_buffer_height(),x_live_bg_rgb);
                            pb_erase_depth_stencil_buffer(0,0,
                                pb_back_buffer_width(),pb_back_buffer_height());
                        }
                        {
                            DWORD t=GetTickCount();
                            x_live_render_failed=0;
                            if (!x_live_drawn && !(show_motion?midpoint_render_motion():xbox_gpu_gpu_render())){
                                x_live_render_failed=1;
                                x_burst_stop_reason=2;
                                x_capture_preview=0;
                                xbox_coop_scheduler.auto_play=0;
                                if(xbox_coop_scheduler.paused &&
                                   x_backend_burst.state==X_backend_RUNNING){
                                    xbox_backend_skip_set(0);
                                    x_textured_fast=x_wait_fast=x_raster_fast=x105_fast=x_gte_fast=x_gte_profile=x_scan_fast=0; x_worker_enabled=0; xbox_direct_direct_set(0); xbox_math_scalar_set(0); xbox_range_range_set(0); x_counter_mode=X_counter_IDLE; xbox_checked_memory_fast_set(0u);
                                    xbox_checked_guest_enable(0);
                                    x_backend_cancel(&x_backend_burst);
                                } else x_backend_request_cancel(&x_backend_burst);
                            }
                            x_backend_gpu_submit_ms=x_live_drawn?xbox_gpu_gpu_stats().submit_ms:(uint32_t)(GetTickCount()-t);
                            x_live_drawn=0;
                            if(x_capture_preview && x_capture_capture_ok && x_blend_count &&
                               x_blend_log[x_blend_count-1].yield==xbox_coop_safe_yield_count)
                                x_blend_log[x_blend_count-1].submitted=1;
                        }
                    } else {
                        uint32_t outw=pb_back_buffer_width(), outh=pb_back_buffer_height();
                        uint32_t pitch=pb_back_buffer_pitch();
                        DWORD started=GetTickCount();
                        int painted=0;
                        /* CPU pixels can be written only after NV2A retires. */
                        while (busy_wait() && (DWORD)(GetTickCount()-started)<150u) {}
                        if (!busy_wait()) {
                            if(!x_live_preview_attempted){
                                x_live_preview_attempted=1;
                                xbox_hold_display_cache=malloc(sizeof(*xbox_hold_display_cache));
                                if(xbox_hold_display_cache)xbox_hold_hold_reset(xbox_hold_display_cache);
                                else ++xbox_coop_scanout_failures;
                            }
                            if (xbox_hold_display_cache && xbox_coop_scheduler.paused &&
                                (!xbox_hold_display_cache->valid ||
                                  xbox_hold_display_cache->last_yield!=xbox_coop_safe_yield_count)) {
                                /* ONLY read guest VRAM at a cooperative VSync park.
                                   Render into Xbox-side cache, never a guest alias. */
                                DWORD begin_capture=GetTickCount();
                                int captured=xbox_hold_hold_capture(xbox_hold_display_cache,
                                        xbox_preview_read_word,0,
                                        xbox_display_area_x(),xbox_display_area_y(),
                                        xbox_display_mode_width(),xbox_display_mode_height(),
                                        xbox_display_mode_rgb24(),xbox_coop_safe_yield_count);
                                xbox_timing_timing_capture(&xbox_timing_perf,
                                                     GetTickCount()-begin_capture);
                                if (captured) {
                                    ++xbox_coop_scanouts;
                                    if (xbox_coop_has_hash &&
                                        xbox_coop_last_hash!=xbox_hold_display_cache->last_hash)
                                        ++xbox_coop_changes;
                                    xbox_coop_last_hash=xbox_hold_display_cache->last_hash;
                                    xbox_coop_has_hash=1;
                                } else ++xbox_coop_scanout_failures;
                            }
                            /* While worker RUNS this reads only the cached Xbox
                               pixels. It NEVER touches guest RAM or PS1 VRAM. */
                            DWORD begin_copy=GetTickCount();
                            painted=xbox_hold_hold_blit(xbox_hold_display_cache,
                                (uint32_t*)pb_back_buffer(),pitch,outw,outh);
                            xbox_timing_timing_blit(&xbox_timing_perf,GetTickCount()-begin_copy);
                            if(painted) __asm__ __volatile__("sfence" ::: "memory");
                        }
                        if (!painted && !busy_wait()) {
                            /* Neutral background only before the FIRST frame. */
                            pb_fill(0,0,outw,outh,0x00101624);
                        }
                    }
                    if(xbox_coop_scheduler.paused &&
                       x_backend_burst.state==X_backend_CANCELLED &&
                       !x_backend_csv_status && (x_backend_burst.count || x_backend_burst.limit==X_sample_CAP))
                        x_sample_save();
                    if(x_blend_request && xbox_coop_scheduler.paused && x_backend_burst.state==X_backend_IDLE && x_blend_count)
                        x_blend_export();
                    format_draw=xbox_timing_read_tsc();
                    compact_draw=x_coop_compact(x_backend_burst.state,x_backend_burst.mode,xbox_coop_hud);
                    pb_erase_text_screen();
                    if(compact_draw){
                        if(x_backend_burst.title){
                            drawfps_live(fps_live.tenths,active_wide_live);
                        }
                        else pb_print("%s %u/%u  B:STOP\n",x_health_name(),x_backend_burst.count,x_backend_burst.limit?x_backend_burst.limit:X_backend_FRAMES);
                    }else if (xbox_coop_hud && diagnostics_session) {
                        Xbox_gpu_GpuStats g=xbox_gpu_gpu_stats();
                        pb_print("OPENSPYROX ALPHA: FLIGHT A/B\n");
                        if(x_live_preview_attempted && !xbox_hold_display_cache)
                            pb_print("CPU PREVIEW BUFFER UNAVAILABLE\n");
                        if(x_backend_burst.state==X_backend_IDLE)
                            pb_print("ABR2:%u SKIP:%u FADE CSV:%u\n",g.fade_count,g.alpha_skipped,x_blend_status);
                        pb_print("GAME:%u.%02u FPS WORK:%u MS GP0:%u.%u MS\n",
                            xbox_timing_perf.fps_x100/100u,xbox_timing_perf.fps_x100%100u,
                            xbox_timing_perf.work_last_ms,
                            xbox_timing_perf.draw_last_tenths_ms/10u,
                            xbox_timing_perf.draw_last_tenths_ms%10u);
                        pb_print("WORKER:%s  YIELD:%u  AUTO:%u  VIEW:%s\n",
                            xbox_coop_scheduler.paused?"PARKED":"RUNNING",
                            xbox_coop_safe_yield_count,(unsigned)xbox_coop_scheduler.auto_play,
                            x_capture_preview?"NV2A":"CPU");
                        pb_print("GPU VERT:%u TEX:%u/%u MISSING:%u ATLAS:%u MS\n",
                            g.vertices,g.valid_textured,g.textured_packets,
                            g.missing_textures,g.atlas_ms);
                        pb_print("TEX MODE:PRODUCT  GPU ERR:%u/%u/%u\n",
                            g.alloc_fail,g.overflow,g.invalid);
                        if(x_backend_burst.title)
                            pb_print("TITLE FRAMES:%u CSV:%u STOP:%u START:%u\n",
                                title_count,x_backend_csv_status,x_burst_stop_reason,title_pad.edges);
                        else pb_print("RUN:%s STATE:%u FRAMES:%u/%u CSV:%u STOP:%u\n",
                            x_backend_burst.mode?x_health_name():"NONE",
                            x_backend_burst.state,x_backend_burst.count,x_backend_burst.limit?x_backend_burst.limit:X_backend_FRAMES,
                            x_backend_csv_status,x_burst_stop_reason);
                        if(x_backend_burst.title && title_count){
                            TitleRow *r=&title_rows[(title_count-1)%X_live_HISTORY];
                            pb_print("TITLE MODE:%u STEP:%u POLLS:%u\n",r->mode,r->step,r->polls);
                        }else pb_print("MEAN WALL:%u MS OBS FPS:%u.%02u MEAN WORK:%u MS\n",
                            x_burst_wall_mean(),x_burst_wall_fps_x100()/100u,
                            x_burst_wall_fps_x100()%100u,x_backend_mean_work(&x_backend_burst));
                        if(x_backend_burst.count){
                            const X_backend_Sample *s=&x_backend_burst.sample[x_backend_burst.count-1u];
                            pb_print("LAST WALL:%u WORK:%u NON-GP0:%u.%u MS\n",
                                s->wall_ms,s->work_ms,s->non_gp0_tenths_ms/10u,
                                s->non_gp0_tenths_ms%10u);
                            pb_print("LAST SKIPPED:%u BLEND PKT:%u DROP:%u BAD:%u\n",
                                s->skipped,s->blend_packets,
                                s->capture_drops,s->capture_bad_pointers);
                            {const Xbox_wrapped_Interval *p=&x_wrapped_detail[x_backend_burst.count-1u];
                             pb_print("FILE:%u.%u VRAM:%u.%u PAD:%u.%u OTHER:%u.%u MS\n",
                                p->tenths[X_wrapped_FILE_IO]/10u,p->tenths[X_wrapped_FILE_IO]%10u,
                                p->tenths[X_wrapped_VRAM_TRANSFER]/10u,p->tenths[X_wrapped_VRAM_TRANSFER]%10u,
                                p->tenths[X_wrapped_PAD_POLL]/10u,p->tenths[X_wrapped_PAD_POLL]%10u,
                                p->unattributed_tenths/10u,p->unattributed_tenths%10u);
                            }
                        }
                        if(x_backend_burst.state==X_backend_ARMED && x_math_seek.active)
                            pb_print(x_backend_burst.title?"SEEKING %u/160 BACK:STOP\n":"SEEKING SCENE %u/160 B:STOP\n",x_math_seek.seen);
                        else if(x_burst_stop_reason==5)
                            pb_print("SCENE MISSED. REBOOT AND ARM EARLIER.\n");
                        else pb_print("DOWN/X:600 LEFT:BASE DOWN:FAST A:120 Y:24\n");
                        if(x_backend_burst.state==X_backend_ARMED && !x_math_seek.active && x_backend_burst.mode==X_backend_SKIP)
                            pb_print("RIGHT:%s X:600 START:TITLE\n",x_live_point?"POINT":"ORIGINAL");
                        else if(x_backend_burst.state==X_backend_DONE && x_backend_burst.limit==X_sample_CAP)
                            pb_print("RIGHT:%s LIGHT:PRODUCT X:HUD\n",x_live_point?"POINT":"ORIGINAL");
                        else pb_print("UP:CPU/GPU A:AUTO\n");
                        pb_print("BOTH MODES SKIP OPAQUE CPU. REBOOT AFTER TEST!\n");
                    }
                    drawStart=xbox_timing_read_tsc();
                    if(compact_draw && x_backend_burst.title && suite_tour.stage && suite_tour.stage<=SCAN_tour){
                        if(sweep_launch)pb_print("\n\n  ALPHA  %u/35  LEVEL %u  %s  %u/13696\n",suite_tour.slot+1,level_tour(suite_tour.slot),suite_tour.tick>=3*PASS_tour?(enabled_motion?"GEM 60":"GEM 30"):suite_tour.tick>=2*PASS_tour?"UNCAPPED HOLD":enabled_motion?"INTERPOLATED":"CLASSIC",n_tour);
                        else if(suite_tour.stage==ACTION_tour)pb_print("\n\n   1/4 GAMEPLAY  PHASE %u\n",act_live.phase);
                        else if(suite_tour.tick>=2*PASS_tour && suite_tour.tick<5*PASS_tour)
                            pb_print("\n\n   LEVEL %u   UNCAPPED TEST   SCREEN HELD\n",level_tour(suite_tour.slot));
                        else pb_print("\n\n   2/4 SCAN %u/35  LEVEL %u  %s  %u/17920\n",suite_tour.slot+1,level_tour(suite_tour.slot),enabled_motion?"INTERPOLATED":"ORIGINAL",n_tour);
                        pb_draw_text_screen();
                    }else if(compact_draw && x_backend_burst.title && benchmarkRoute.selected){
                        pb_print("\n\n   AUTO %u/4  %s   %s  %u/210\n",benchmarkRoute.phase,
                            benchmarkRoute.dialog?"BALLOONIST":benchmarkRoute.actor?"APPROACH":"ARTISANS",
                            enabled_motion?"INTERPOLATED":"ORIGINAL",benchmarkRoute.tick+1);
                        pb_draw_text_screen();
                    }else if(compact_draw && x_backend_burst.title && lab_mode){
                        pb_fill(26,32,588,32,0x00132233);
                        if(lab_count){
                            pb_print("\n\n   LAB %u/12   %s  STEP %u/9   LOAD %u\n",
                                lab_scene.level+1,lab_names[lab_scene.level],lab_scene.step+1,lab_scene.load);
                        }else pb_print("\n\n   OPENSPYROX ALPHA   PREPARING LAB\n");
                        pb_draw_text_screen();
                    }else if(compact_draw && x_backend_burst.title)overlay_precision(&picker_live,&debug_live);
                    else pb_draw_text_screen();
                    if(uncappedBenchmark && !x_live_drawn){
                        if(!raw_stream){
                            pb_erase_text_screen();
                            pb_print("\n\n\n    ALPHA %sUNCAPPED BENCHMARK\n    DISPLAY HOLDS WHILE RENDERING OFFSCREEN\n    WAIT FOR RESULTS OR HOLD START + BACK\n",benchmarkMode==Second_mode?"2/2 ":"");
                            pb_draw_text_screen();
                        }
                    }else if(auto_scene && !x_live_drawn){
                        pb_erase_text_screen();
                        pb_print("\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n    ALPHA %s %u/9  %s  %u\n",benchmarkMode==Both_mode?"1/2":"AUTO",report_scene.phase+1,names_scene[report_scene.phase],report_scene.id+1);
                        pb_draw_text_screen();
                    }else if(diagnostics_session && game_world && !x_live_drawn && !debug_live.hud && !picker_live.open && !precision_live.motion.pose.state){
                        pb_erase_text_screen();
                        extern unsigned pauseReplay_pause,pauseStrips_pause;
                        pb_print("\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n\n            ALPHA %s E%d P%u S%u R%u %uMS\n",
                            live_world?"NATIVE":enabled_world?"CLASSIC":failure_world?"FALLBACK":"LOADING",
                            failure_world?failure_world:(logError_world?-8:0),pauseReplay_pause,pauseStrips_pause,pauseReason_pause,menuMs_pause);
                        if(menuMs_pause)pb_print("            INPUT %u GAME %u DRAW %u COPY %u X%u\n",
                            (unsigned)inputMs_pause,(unsigned)(guestMs_pause-inputMs_pause),
                            (unsigned)(menuMs_pause-guestMs_pause),readMs_pause,readCount_pause);
                        pb_draw_text_screen();
                    }
                    waitStart=xbox_timing_read_tsc();
                    if(late_live){
                        /* pb_finished queues the swap. Keep it behind the same
                         * two-refresh deadline even when drawing finishes early. */
                        if(x_live_due(pacing,pb_get_vbl_counter(),1)){
                            ++pacing->covered;
                            ++pacing->elapsed;
                        }else{
                            ++pacing->waits;
                            ++pending_frame_live.waits;
                            pb_wait_for_vbl();
                        }
                        pacing->armed=0;
                        uint64_t after_live=xbox_timing_read_tsc();
                        late_cycles_live=(uint32_t)(after_live-waitStart);
                        vbl_wait+=late_cycles_live;
                        pending_frame_live.vbl+=late_cycles_live;
                        waitStart=after_live;
                    }
#ifdef CD_FILM_disc
                    titleImage_soundtrack=raw_stream?NULL:pb_back_buffer();
#endif
                    DWORD present_start=GetTickCount();
                    /* Leave the display on the last capped view. Finish all
                     * queued work before reusing this same offscreen target. */
                    while(raw_stream?busy_wait():pb_finished()){
                        if(x_backend_burst.title && xbox_coop_scheduler.paused &&
                           (DWORD)(GetTickCount()-present_start)>=2000u){
                            x_live_note("present_timeout",x_capture_capture_records,0);
                            x_burst_stop_reason=2;x_live_render_failed=1;
                            xbox_coop_scheduler.auto_play=0;
                            x_backend_cancel(&x_backend_burst);
                            if(!x_backend_csv_status)x_sample_save();
                            break;
                        }
                    }
                    if(timingPause_pause && !raw_stream && !x_live_render_failed)queuedPause_pause();
                    // Input poll to completed menu submission, excluding scanout.
                    if(timingPause_pause){
                        DWORD elapsed_pause=GetTickCount()-startTick_pause;
                        if(elapsed_pause>1000u)timingPause_pause=0;
                        else if(!x_live_render_failed && precision_live.motion.pose.state==2 &&
                                 submittedMenu_pause && !cleanFrame_pause){
                            menuMs_pause=elapsed_pause;
                            readMs_pause=pauseCopyMs_pause;readCount_pause=pauseCopyCount_pause;
                            if(guestMs_pause<inputMs_pause || guestMs_pause>elapsed_pause)guestMs_pause=inputMs_pause;
                            timingPause_pause=0;
                        }
                    }
                    if(raw_stream){
                        uint64_t end_profile=xbox_timing_read_tsc();
                        drain_stream+=(unsigned)(end_profile-waitStart);
                        if(profile_profile){
                            drain_profile+=(unsigned)(end_profile-waitStart);
                            if(hasScene_scene && !hold_live && x_capture_capture_ok && !x_live_render_failed)frame_profile(end_profile);
                        }
                    }
                    if(!raw_stream && x_backend_burst.title && x_backend_burst.state==X_backend_RUNNING &&
                       hasScene_scene && x_capture_capture_ok && x_capture_preview && !x_live_render_failed){
                        present_live(&fps_live,GetTickCount());
                        ++submissions_motion; ++displays_world; if(profile_profile && !uncappedBenchmark)frame_profile(xbox_timing_read_tsc());
                        motion_stats_motion.last_tick=pb_get_vbl_counter();
                        motion_stats_motion.last_serial=precision_live.motion.pose.serial;
                        motion_stats_motion.last_state=precision_live.motion.pose.state;
                        if(show_motion){
                            ++motion_stats_motion.submitted[precision_live.motion.pose.state];
                            ++motion_stats_motion.midpoints;
                            motion_stats_motion.queued=motion_stats_motion.row;
                            ++motion_stats_motion.by[motion_stats_motion.queued].mid;
                            /* With no extra guest wait, check the same fenced page
                             * at tick +1 during polling or before the next capture. */
                            motion_stats_motion.no_hold+=!holds_live;
                            flip_motion=(Flip_motion){holds_live?1:POLL_ENDPOINT_input,pb_get_vbl_counter(),x_live_bg_rgb,precision_live.motion.pose.level,
                                precision_live.motion.pose.state,active_wide_live,compact_draw,precision_live.motion.pose.page};
                            if(menu_pad(flip_motion.state)){
                                picker_precision=picker_live;
                                frozen_precision=debug_live;
                                unsigned page=precision_live.motion.pose.page;
                                ++motion_stats_motion.menu;
                                ++motion_stats_motion.pages[page<4?page:4];
                            }
                            motion_stats_motion.rescue+=flip_motion.state==8;
                            if(flip_motion.state==8 && title_word(0x80077058u)<4)++motion_stats_motion.early_dragon;
                        }
                    }
                    x_live_submitted(pacing,pb_get_vbl_counter(),!raw_stream && route && !x_live_render_failed &&
                        x_backend_burst.state==X_backend_RUNNING);
                    finish_wait=(uint32_t)(xbox_timing_read_tsc()-waitStart);
                    pending_frame_live.present+=finish_wait;
                    if(x_backend_burst.state==X_backend_RUNNING && !xbox_coop_scheduler.paused){
                        ++x_draw_pending.extra;
                        x_draw_pending.extra_hud+=(uint32_t)(waitStart-format_draw);
                        x_draw_pending.extra_vbl+=vbl_wait;
                    }
                    ++xbox_coop_ui_frames;
                }
                if(x_live_auto_launch && !warming && x_backend_burst.state==X_backend_RUNNING &&
                   xbox_coop_scheduler.paused && boot_poly<32)
                    boot_sample(x_capture_capture_records && x_capture_preview && !x_live_render_failed,x_backend_gpu_submit_ms);
                /* The fixed boot buffer stops at 32 polygons. Export at stop
                 * with TITLE so no CSV or trace write stalls the flyby. */
                if(x_backend_burst.title && xbox_coop_scheduler.paused && x_capture_capture_yield==xbox_coop_safe_yield_count)
                    xbox_capture_capture_reset();
                if(xbox_coop_scheduler.paused && x_backend_burst.title && x_burst_stop_reason==4 &&
                   x_backend_csv_status && !xbox_coop_scheduler.handoff_errors){
                    x_live_terminal=1;
                    continue;
                }
                /* Resume ONLY after main thread finished reading the PS1
                   framebuffer and issuing all pbkit presentation calls. */
                if (xbox_coop_scheduler.paused &&
                    (advance_once || xbox_coop_scheduler.auto_play) &&
                    (x_backend_burst.state==X_backend_IDLE || x_backend_burst.state==X_backend_RUNNING ||
                     (x_backend_burst.state==X_backend_ARMED && x_math_seek.active))){
                    int testing=(x_backend_burst.state==X_backend_RUNNING);
                    /* Toggle ONLY at the parked VSync handoff.
                       All textured/alpha/VRAM transfer CPU paths remain live. */
                    /* Both runs use the SAME CPU raster-skip mode.
                     * Both modes retain the compact HUD and every new-frame flip. */
                    xbox_backend_skip_set(testing?1u:0u);
                    xbox_checked_memory_fast_set((testing || warming)?1u:0u);
                    /* Retain the full diagnostic mode outside live gameplay. */
                    int counted_live=testing && !x_backend_burst.title;
                    x_counter_mode=counted_live ? X_counter_COUNT : X_counter_IDLE;
                    xbox_range_range_set(testing || warming);
                    xbox_math_scalar_set(testing || warming);
                    xbox_direct_direct_set(testing || warming);
                    /* Region deltas correspond to cumulative fallback counters.
                     * Carry them through a packet-free resume. */
                    if(counted_live && x_backend_burst.empty_streak)x_worker_enabled=1;
                    else x_worker_resume(counted_live);
                    x_gte_gte=(X_gte_Gte){0};
                    const TitleRow *profile_row=title_count?&title_rows[(title_count-1)%X_live_HISTORY]:NULL;
                    light_live=profile_row?light_mode_live(testing && x_backend_burst.title,profile_row->game_state,profile_row->demo_mode):0;
                    ++epoch_live;
                    int profiling_mixer=!sweep_launch && testing && x_backend_burst.title && suite_tour.stage==SCAN_tour &&
                        suite_tour.tick>=4*PASS_tour && suite_tour.tick<5*PASS_tour && !suite_tour.error;
                    sampling_live=!profiling_mixer && light_live && !debug_live.active && trial_live==BULK_live && (title_count&63u)==0;
                    x_scan_fast=testing; x_gte_profile=testing && (!light_live || sampling_live);
                    x_gte_begin=xbox_timing_read_tsc();
                    x_gte_fast=testing;
                    x105_fast=testing;
                    x_raster_live=(X_raster_Profile){0}; x_raster_samples=0;
                    x_raster_fast=testing;
                    x_wait_pending.vbl=vbl_wait;
                    x_wait_pending.finish=finish_wait;
                    x_wait_pending.ui=(uint32_t)(x_gte_begin-x_wait_boundary);
                    x_wait_clear=x_wait_texels=0;
                    x_wait_fast=testing;
                    x_textured_samples=x_textured_texels=0;
                    x_textured_fast=testing && x_backend_burst.tex8;
                    x_draw_pending=(X_coop_UI){.compact=compact_draw,
                        .scene=(uint32_t)(format_draw-scene_draw),
                        .format=(uint32_t)(drawStart-format_draw),
                        .draw=(uint32_t)(waitStart-drawStart-late_cycles_live)};
                    if(testing && x_backend_burst.title){
                        /* Publish only while parked. Consume the arming press and
                         * suppress the firmware reboot chord. */
                        unsigned buttons=(b[SDL_CONTROLLER_BUTTON_START]?PAD_START:0) |
                            (b[SDL_CONTROLLER_BUTTON_X]?PAD_SQUARE:0) |
                            (b[SDL_CONTROLLER_BUTTON_LEFTSHOULDER]?PAD_L1:0) |
                            (b[SDL_CONTROLLER_BUTTON_RIGHTSHOULDER]?PAD_R1:0) |
                            (b[SDL_CONTROLLER_BUTTON_LEFTSTICK]?PAD_SELECT:0) |
                            (b[SDL_CONTROLLER_BUTTON_A]?PAD_CROSS:0) |
                            (b[SDL_CONTROLLER_BUTTON_B]?PAD_CIRCLE:0) |
                            (b[SDL_CONTROLLER_BUTTON_Y]?PAD_TRIANGLE:0) |
                            (b[SDL_CONTROLLER_BUTTON_DPAD_UP]?PAD_UP:0) |
                            (b[SDL_CONTROLLER_BUTTON_DPAD_RIGHT]?PAD_RIGHT:0) |
                            (b[SDL_CONTROLLER_BUTTON_DPAD_DOWN]?PAD_DOWN:0) |
                            (b[SDL_CONTROLLER_BUTTON_DPAD_LEFT]?PAD_LEFT:0);
                        if(pad)buttons=x_live_axes(buttons,
                            SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTX),
                            SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_LEFTY),
                            SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT),
                            SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_TRIGGERRIGHT));
                        if(!cinema_render && !actions_enabled_live && !b[SDL_CONTROLLER_BUTTON_BACK])buttons=manual_pad_live(buttons);
                        int connected=pad && SDL_GameControllerGetAttached(pad);
                        /* Use physical attachment before synthetic input takes over.
                         * The four flights make no motor requests. Read only at park. */
                        unsigned phase_view=actions_enabled_live?act_live.phase:0;
                        if(!b[SDL_CONTROLLER_BUTTON_BACK] && (!actions_enabled_live ||
                           (drive_live && phase_view>=MOVE_live && phase_view<=RESCUE_TEST_live &&
                            !act_live.done && !act_live.error))){
                            ++motor_view.log[phase_view].samples;
                            unsigned cmd_view=command_view(title_word(0x800757d8u),title_word(0x80075714u),
                                actions_enabled_live || title_word(0x800757a4u),title_word(0x80075800u));
                            if(cmd_view || motor_view.command || motor_view.requested || motor_view.failed)
                                output_view(connected?pad:NULL,cmd_view,phase_view,GetTickCount());
                        }else stop_view();
                        if(smoke_run || actions_enabled_live || auto_scene || cinema_render){buttons=0;connected=1;}
                        else {
                            unsigned before=enabled_motion;
                            buttons=controls_live(buttons,click_pad || down_pad,
                                                connected && !b[SDL_CONTROLLER_BUTTON_BACK]);
                            click_pad=0;
                            if(before!=enabled_motion){
                                ++motion_stats_motion.toggles;
                                /* Start a fresh sample window using actual flip times. */
                                fps_live.next=fps_live.used=0;
                            }
                        }
                        // The poll before rendering usually supplied the frame already.
                        // Only an empty park may defer the edge, for one sample.
                        // A short tap can end between UI polls and the next
                        // guest pad sample. Consume its edge once at a safe park.
                        if(pressLatch_pause && connected && !cinema_render && !b[SDL_CONTROLLER_BUTTON_BACK] &&
                           !title_word(0x800757d8u) && game_world && enabled_world &&
                           !sweep_launch && !auto_scene)buttons|=PAD_START;
                        pressLatch_pause=0;
                        unsigned pressed_pause=!!(buttons&PAD_START);
                        if(!connected || b[SDL_CONTROLLER_BUTTON_BACK] || !game_world ||
                           title_word(0x800757d8u) || !enabled_world || sweep_launch || auto_scene){
                            deferredStart_pause=armPause_pause=0;
                        }else{
                            if(deferredStart_pause){
                                if(armPause_pause)pauseReason_pause=3;
                                buttons|=PAD_START;
                                deferredStart_pause=armPause_pause=0;
                            }else if(pressed_pause && !startDown_pause && armPause_pause){
                                buttons&=~PAD_START;
                                deferredStart_pause=1;
                            }
                        }
                        if((buttons&PAD_START) && !sweep_launch && game_world && enabled_world &&
                           !title_word(0x800757d8u) && !b[SDL_CONTROLLER_BUTTON_BACK] && connected)
                            publishPause_pause();
                        startDown_pause=pressed_pause;
                        if(timingPause_pause && (buttons&PAD_START) && !sentStart_pause){
                            inputMs_pause=GetTickCount()-startTick_pause;sentStart_pause=1;
                        }
                        static unsigned held313j;
                        if(!diagnostics_session && !smoke_run && !auto_scene && !enabled_replay)
                            buttons=filter313j(&title_pad,&held313j,buttons);
                        /* Consume the demo chord before it reaches LaunchCrashDemo.
                         * Keep the guest parked for the entire performance. */
                        if((buttons&(PAD_L1|PAD_TRIANGLE))==(PAD_L1|PAD_TRIANGLE)){
                            int shortcut=trigger_film(connected,b[SDL_CONTROLLER_BUTTON_BACK],buttons,
                                title_word(0x800757d8u),title_word(0x80078d78u),title_word(0x80078d88u),
                                title_pad.released && xbox_coop_scheduler.paused,
                                lab_mode || smoke_run || auto_scene || actions_enabled_live ||
                                cinema_render || sweep_launch || enabled_replay || diagnostics_session);
#ifdef CD_FILM_disc
                            if(shortcut==RUN_film){
                                watch_soundtrack(pad,&x_burst_last_park_ms,&x_wait_boundary);
                                memset(xbox_memory_guest_checked(0x80078d80u,4),0,4);
                                title_pad.released=0;
                                pressLatch_pause=0;
                            }
#endif
                            if(shortcut!=PASS_film)buttons=PAD_TRIANGLE;
                        }
                        title_sample(&title_pad,connected,lab_mode?0:buttons,b[SDL_CONTROLLER_BUTTON_BACK]);
                    }
                    /* Only publish while the worker is parked. A draw spanning a
                     * handoff keeps the setting latched at its start. */
                    if(benchmarkRoute.selected || suite_tour.stage){
                        unsigned on=benchmarkRoute.selected?(benchmarkRoute.phase==2 || benchmarkRoute.phase==4):
                            suite_tour.stage==SCAN_tour?((suite_tour.tick>=PASS_tour && suite_tour.tick<2*PASS_tour) || (sweep_launch && suite_tour.tick>=4*PASS_tour)):
                            suite_tour.stage==ACTION_tour;
                        if(on!=enabled_motion){
                            ++motion_stats_motion.toggles;
                            enabled_motion=on;fps_live.next=fps_live.used=0;
                        }
                    }
                    precision_live.motion.requested_off_native=!enabled_motion || !align_live;
                    enabled_live=warming || (testing && x_backend_burst.title);
                    unsigned phase_hot_live=3;
                    if(profile_row && profile_row->game_state==8)phase_hot_live=1;
                    else if(profile_row && !profile_row->game_state)phase_hot_live=0;
                    if(profiling_mixer)arm_mixer();
                    else arm_hot_live(title_count,phase_hot_live,profile_row?profile_row->level:0,
                        testing && x_backend_burst.title && profile_row && light_live && !sampling_live &&
                        trial_live==BULK_live && !debug_live.active && !debug_live.hud && !debug_live.mask &&
                        !x_backend_burst.empty_streak && !profile_row->demo_mode &&
                        (!profile_row->game_state || profile_row->game_state==8));
                    if(testing && x_backend_burst.title)x_live_resume_clock();
                    if(auto_scene && uncappedBenchmark){
                        // Enter offscreen mode only after paced warmup. The
                        // game still advances with its virtual wait counter.
                        fast_stream=testing && enabled_world && report_scene.phase!=Warm_scene;
                    }else if(fast_stream && (suite_tour.tick>=DURATION_launch || (sweep_launch && suite_tour.tick>=3*PASS_tour) || suite_tour.stage!=SCAN_tour || suite_tour.error))
                        fast_stream=0;
                    if(sweep_launch && verify_match){
                        if(startDraw_match==submitted_match || submitted_match!=capture_match || levelDraw_match!=level_tour(suite_tour.slot) || x_live_render_failed){
                            suite_tour.error=29;
                        }else{
                            native_match[n_tour-1]=triangles_match;
                            checked_match++;
                        }
                        verify_match=0;
                        if(suite_tour.error){stop_view();report_live();save_tour(NULL);continue;}
                    }
                    if(testing && x_backend_burst.title)published_live=pb_get_vbl_counter();
                    if(smoke_run)resume_run();
                    resumed_live=xbox_timing_read_tsc();
                    if(xbox_coop_coop_resume(&xbox_coop_scheduler))
                        xbox_timing_timing_resume(&xbox_timing_perf,GetTickCount());
                    else{
                        xbox_backend_skip_set(0);
                        x_textured_fast=x_wait_fast=x_raster_fast=x105_fast=x_gte_fast=x_gte_profile=x_scan_fast=0; x_worker_enabled=0; xbox_direct_direct_set(0); xbox_math_scalar_set(0); xbox_range_range_set(0); x_counter_mode=X_counter_IDLE; xbox_checked_memory_fast_set(0u);
                        if(testing || x_backend_burst.state==X_backend_ARMED){
                            xbox_checked_guest_enable(0);x_backend_cancel(&x_backend_burst);
                            x_burst_stop_reason=6;xbox_coop_scheduler.auto_play=0;
                            if(x_backend_burst.limit==X_sample_CAP && xbox_coop_scheduler.paused)x_sample_save();
                        }
                    }
                }
                continue;
            }
            if(xbox_coop_scheduler.joined && x_live_auto_launch)boot_save();
            if(xbox_coop_scheduler.joined && x_backend_burst.limit==X_sample_CAP &&
               (x_backend_burst.state==X_backend_RUNNING || x_backend_burst.state==X_backend_ARMED)){
                x_burst_stop_reason=7;
                x_backend_cancel(&x_backend_burst);
                xbox_coop_scheduler.auto_play=0;
                x_sample_save();
            }
            /* Once the worker exits and is joined, old diagnostic pages
               may inspect game memory safely again. */
        }
        { uint32_t sdl_mask = 0;
          for (i = 0; i < SDL_CONTROLLER_BUTTON_MAX && i < 32; ++i)
              if (b[i]) sdl_mask |= (uint32_t)1u << i;
          xbox_pad_pad_snapshot(pad != NULL, sdl_mask); }
        if (b[SDL_CONTROLLER_BUTTON_START] && b[SDL_CONTROLLER_BUTTON_BACK]) {
            DWORD now = GetTickCount();
            if (!reboot_start) reboot_start = now;
            if ((DWORD)(now - reboot_start) >= 1500u)
                {stop_view();HalReturnToFirmware(HalRebootRoutine);}
        } else reboot_start = 0;
        { int frame_page=(xbox_guest_report()->step<0 && xbox_debug_detail_page==7);
          if (frame_page) {
              if (b[SDL_CONTROLLER_BUTTON_A] && !old[SDL_CONTROLLER_BUTTON_A])
                  xbox_step_aspect_mode ^= 1u;
              if (b[SDL_CONTROLLER_BUTTON_B] && !old[SDL_CONTROLLER_BUTTON_B])
                  xbox_step_hud ^= 1u;
          }
          { int zoom_page=(xbox_guest_report()->step<0 && xbox_debug_detail_page==6);
          if (zoom_page) {
              uint32_t fw=xbox_display_mode_width(), fh=xbox_display_mode_height();
              if (b[SDL_CONTROLLER_BUTTON_A] && !old[SDL_CONTROLLER_BUTTON_A]) {
                  if (xbox_focus_zoom_level==0) {
                      xbox_focus_center_x=fw/2u; xbox_focus_center_y=fh/2u;
                  }
                  xbox_focus_zoom_level=(xbox_focus_zoom_level+1u)%3u;
                  xbox_focus_dirty=1;
              }
              if (b[SDL_CONTROLLER_BUTTON_B] && !old[SDL_CONTROLLER_BUTTON_B]) {
                  xbox_focus_zoom_level=0;
                  xbox_focus_center_x=fw/2u; xbox_focus_center_y=fh/2u;
                  xbox_focus_dirty=1;
              }
              if (xbox_focus_zoom_level>0) {
                  if (b[SDL_CONTROLLER_BUTTON_DPAD_LEFT] && !old[SDL_CONTROLLER_BUTTON_DPAD_LEFT]) {
                      xbox_focus_pan(fw,fh,xbox_focus_zoom_level,&xbox_focus_center_x,&xbox_focus_center_y,-1,0); xbox_focus_dirty=1;
                  }
                  if (b[SDL_CONTROLLER_BUTTON_DPAD_RIGHT] && !old[SDL_CONTROLLER_BUTTON_DPAD_RIGHT]) {
                      xbox_focus_pan(fw,fh,xbox_focus_zoom_level,&xbox_focus_center_x,&xbox_focus_center_y,1,0); xbox_focus_dirty=1;
                  }
                  if (b[SDL_CONTROLLER_BUTTON_DPAD_UP] && !old[SDL_CONTROLLER_BUTTON_DPAD_UP]) {
                      xbox_focus_pan(fw,fh,xbox_focus_zoom_level,&xbox_focus_center_x,&xbox_focus_center_y,0,-1); xbox_focus_dirty=1;
                  }
                  if (b[SDL_CONTROLLER_BUTTON_DPAD_DOWN] && !old[SDL_CONTROLLER_BUTTON_DPAD_DOWN]) {
                      xbox_focus_pan(fw,fh,xbox_focus_zoom_level,&xbox_focus_center_x,&xbox_focus_center_y,0,1); xbox_focus_dirty=1;
                  }
              }
          }
          if (g_data_overlay_count>0) {
              if (!zoom_page) {
                  if (b[SDL_CONTROLLER_BUTTON_DPAD_RIGHT] && !old[SDL_CONTROLLER_BUTTON_DPAD_RIGHT])
                      selected=(selected+1)%g_data_overlay_count;
                  if (b[SDL_CONTROLLER_BUTTON_DPAD_LEFT] && !old[SDL_CONTROLLER_BUTTON_DPAD_LEFT])
                      selected=(selected+g_data_overlay_count-1)%g_data_overlay_count;
              }
              if (b[SDL_CONTROLLER_BUTTON_A] && !old[SDL_CONTROLLER_BUTTON_A] && xbox_guest_report()->step==0) apply_overlay();
              ov=&g_data_overlays[selected];
          }
          }
        }
        if (b[SDL_CONTROLLER_BUTTON_B] && !old[SDL_CONTROLLER_BUTTON_B] && xbox_guest_report()->step == 0) reset_main();
        if (b[SDL_CONTROLLER_BUTTON_X] && !old[SDL_CONTROLLER_BUTTON_X]) {
            if (xbox_guest_report()->step < 0) xbox_debug_detail_page = (xbox_debug_detail_page + 1) % 41;
            else xbox_guest_instantiate_once(&memory);
        }
        if (b[SDL_CONTROLLER_BUTTON_Y] && !old[SDL_CONTROLLER_BUTTON_Y]) {
            if (xbox_guest_report()->step<0 && (xbox_debug_detail_page==6 || xbox_debug_detail_page==7))
                xbox_control_save_snapshot();
            else {
                if (xbox_guest_report()->step==6) {
                    if (launch_guest()) {
                        for (i=0;i<SDL_CONTROLLER_BUTTON_MAX;++i) old[i]=b[i];
                        /* Don't touch guest state until the first VSync yield. */
                        continue;
                    }
                    /* Thread creation failed. Stay on Stage 6, retry via Y. */
                } else {
                    xbox_boot_advance(&memory);
    xbox_file_close_all();
                }
            }
        }
        for (i = 0; i < SDL_CONTROLLER_BUTTON_MAX; ++i) old[i] = b[i];
        pb_wait_for_vbl();
        pb_reset(); pb_target_back_buffer();
        /* In direct-scanout mode the CPU owns backbuffer pixels, not pb_fill.
           Let all queued GPU writes/target setup retire before touching it. */
        if (xbox_guest_report()->step<0 && xbox_debug_detail_page==7) {
            uint32_t fw=xbox_display_mode_width(), fh=xbox_display_mode_height();
            uint32_t dx=xbox_display_area_x(), dy=xbox_display_area_y();
            uint32_t ow=pb_back_buffer_width(), oh=pb_back_buffer_height();
            uint32_t pitch=pb_back_buffer_pitch();
            uint32_t *surface=(uint32_t *)pb_back_buffer();
            /* A bounded wait gives a recovery path if GPU commands hang.
               Do not write a buffer that is still being rendered by NV2A. */
            DWORD wait_start=GetTickCount();
            while (busy_wait() && (DWORD)(GetTickCount()-wait_start)<1000u) {}
            if (!busy_wait()) {
                xbox_step_present_ok=xbox_step_present_frame(xbox_preview_read_word,0,
                    dx,dy,fw,fh,xbox_display_mode_rgb24(),surface,pitch,ow,oh,
                    xbox_step_aspect_mode,&xbox_step_present_stats);
                if (xbox_step_present_ok) {
                    ++xbox_step_frames;
                    /* pbkit's colour surfaces are WC memory; flush CPU writes
                       before NV2A receives the finished-buffer command. */
                    __asm__ __volatile__("sfence" ::: "memory");
                }
            } else {
                xbox_step_present_ok=0;
                xbox_step_present_stats.reason=3u; /* GPU busy timeout */
            }
            pb_erase_text_screen();
            if (xbox_step_hud || !xbox_step_present_ok) {
                pb_print("PAGE 07/40: PS1 VRAM -> XBOX SCREEN (STATIC)\n");
                pb_print("SOURCE:%ux%u %s  XBOX:%ux%u PITCH:%u\n",
                    fw,fh,xbox_display_mode_rgb24()?"RGB24":"RGB555",ow,oh,pitch);
                pb_print("MODE:%s  STATUS:%d REASON:%u  FRAMES:%u\n",
                    xbox_step_aspect_mode?"1:1":"4:3 FIT",xbox_step_present_ok,
                    xbox_step_present_stats.reason,xbox_step_frames);
                pb_print("A:ASPECT  B:HIDE HUD  X:NEXT  Y:SAVE BMP\n");
                pb_print("STATIC CPU COPY OF SHARED PS1 VRAM\n");
                pb_print("PAGE 07/40\n");
            }
            pb_draw_text_screen(); while (pb_finished()) {}
            continue;
        }
        /* Xbox_triangle: software-rasterized, magnified FIRST TRIANGLE PREVIEW.
           Only runs on the UI thread after the guest worker exits (trap).
           This does not write guest memory, PS1 VRAM or any live game state.
           The original Draw_PushPrim unsupported trap remains unchanged. */
        if (xbox_guest_report()->step < 0 && xbox_debug_detail_page == 27) {
            Xbox_packet_Packet first=xbox_packet_packet_first();
            Xbox_triangle_G3 tri;
            Xbox_triangle_Stats stat={0,0,0,0,0};
            Xbox_state_GpuState gpu=xbox_state_gpu_snapshot();
            int decoded=first.valid && first.sampled_words>=6u &&
                xbox_triangle_decode_g3(first.sample,first.sampled_words,&tri);
            int draw_ok=0, gpu_busy=0;
            DWORD t=GetTickCount();
            /* Use the same busy test and CPU surface rules as VRAM page 07. */
            while(busy_wait() && (DWORD)(GetTickCount()-t)<1000u) {}
            if(!busy_wait()) {
                Xbox_triangle_Backbuffer b={0};
                b.data=(uint8_t*)pb_back_buffer();
                b.width=pb_back_buffer_width();
                b.height=pb_back_buffer_height();
                b.pitch=pb_back_buffer_pitch();
                b.origin_x=120;b.origin_y=240;b.scale=10;
                b.min_source_x=383;b.min_source_y=82;
                xbox_triangle_clear_backbuffer(&b,0x00101624u);
                if(decoded) {
                    int32_t minx=tri.v[0].x,miny=tri.v[0].y;
                    unsigned k;
                    for(k=1;k<3u;++k){
                        if(tri.v[k].x<minx)minx=tri.v[k].x;
                        if(tri.v[k].y<miny)miny=tri.v[k].y;
                    }
                    b.min_source_x=minx;b.min_source_y=miny;
                    stat=xbox_triangle_raster_g3(&tri,
                        (int32_t)gpu.area_x0,(int32_t)gpu.area_y0,
                        (int32_t)gpu.area_x1,(int32_t)gpu.area_y1,
                        (int32_t)gpu.offset_x,(int32_t)gpu.offset_y,
                        xbox_triangle_preview_pixel,&b);
                    draw_ok=stat.accepted && stat.drawn_pixels>0u;
                }
                /* This store fence is needed before handing CPU WC writes
                   back to pbkit for presenting on NV2A. */
                __asm__ __volatile__("sfence" ::: "memory");
            } else gpu_busy=1;
            pb_erase_text_screen();
            pb_print("PAGE 27/40: FIRST GP0 0x30 TRIANGLE\n\n");
            pb_print("PACKET:%u OPCODE:%02X DECODE:%u  SOURCE PIXELS:%u\n",
                first.valid,(unsigned)first.opcode,decoded,stat.drawn_pixels);
            if(decoded) {
                pb_print("V0:(%d,%d) RGB:%u,%u,%u\n",
                    (int)tri.v[0].x,(int)tri.v[0].y,
                    (unsigned)tri.v[0].r,(unsigned)tri.v[0].g,(unsigned)tri.v[0].b);
                pb_print("V1:(%d,%d) RGB:%u,%u,%u\n",
                    (int)tri.v[1].x,(int)tri.v[1].y,
                    (unsigned)tri.v[1].r,(unsigned)tri.v[1].g,(unsigned)tri.v[1].b);
                pb_print("V2:(%d,%d) RGB:%u,%u,%u\n",
                    (int)tri.v[2].x,(int)tri.v[2].y,
                    (unsigned)tri.v[2].r,(unsigned)tri.v[2].g,(unsigned)tri.v[2].b);
            }
            pb_print("SCALE:10X  DRAW:%u  GPU BUSY:%u  CLIPPED:%u\n",
                draw_ok,gpu_busy,stat.clipped);
            pb_print("CPU SOFTWARE RASTER INTO XBOX PREVIEW ONLY\n");
            pb_print("THIS PREVIEW DOES NOT MUTATE VRAM; GAME DOES\n");
            pb_print("GUEST CONTINUES G3; OTHER COMMANDS TRAP\n");
            pb_print("\nX: BOOT PAGE  START+BACK: REBOOT\n");
            pb_print("PAGE 27/40\n");
            pb_draw_text_screen();while(pb_finished()){}
            continue;
        }
        pb_fill(0,0,pb_back_buffer_width(),pb_back_buffer_height(),0x00101624);
        pb_erase_text_screen();
        if (xbox_debug_detail_page && xbox_guest_report()->step < 0) {
            const Xbox_guest_Report *r = xbox_guest_report();
            if (xbox_debug_detail_page == 1) {
                pb_print("PAGE 01/40: GPU QUEUE / VRAM\n\n");
                pb_print("STAGE:%d  TRAP:%d  IMPORT:%s\n",
                    r->step, r->trap, r->import_called ? r->import_called : "none");
                pb_print("FLUSH:%u  RESET:%u  SYNC:%u\n",
                    xbox_queue_flush_calls(), xbox_queue_reset_calls(), xbox_queue_sync_calls());
                pb_print("VRAM OPS @ FLUSH:%u  NEW:%u\n",
                    xbox_queue_last_flush_vram_ops(), xbox_queue_last_flush_new_ops());
                pb_print("FLUSH PIXEL SAMPLE:%04X\n", xbox_queue_last_flush_sample());
                pb_print("VRAM CLEAR:%u  LOAD:%u  STORE:%u  MOVE:%u\n",
                    xbox_vram_clear_calls(), xbox_vram_load_calls(),
                    xbox_vram_store_calls(), xbox_vram_move_calls());
                pb_print("BAD RECTS:%u  PIXELS:%u  RGB555:%04X\n",
                    xbox_vram_bad_rects(), xbox_vram_last_pixels(), xbox_vram_last_colour());
                pb_print("LAST RECT: %u,%u %ux%u  PIXEL:%04X\n",
                    xbox_vram_last_x(), xbox_vram_last_y(), xbox_vram_last_w(),
                    xbox_vram_last_h(), xbox_vram_pixel(xbox_vram_last_x(), xbox_vram_last_y()));
                pb_print("MASK CALLS:%u  SET:%u  CHECK:%u\n",
                    xbox_mask_mask_calls(), xbox_mask_mask_set(), xbox_mask_mask_check());
                pb_print("GP1 HITS:%u  GUEST INVALID:%u\n",
                    xbox_status_gp1_access_count(), xbox_debug_invalid_count());
                pb_print("GP0 20+30+38+3C+34+2A PS1 VRAM RASTER\n");
                pb_print("NO PS1 PRIMITIVES; FRAMEBUFFER VIEW ON PAGE 7\n");
                pb_print("\nX: DISPLAY PAGE     START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 2) {
                pb_print("PAGE 02/40: PS1 DISPLAY CONTROL\n\n");
                pb_print("STAGE:%d TRAP:%d IMPORT:%s\n",
                    r->step, r->trap, r->import_called ? r->import_called : "none");
                pb_print("DISPLAY ENABLE:%u  ON:%u  INVALID:%u\n",
                    xbox_display_enable_calls(), xbox_display_display_on(), xbox_display_bad_enable());
                pb_print("DISPLAY RESET:%u  AREA:%u  XY:%u,%u\n",
                    xbox_display_reset_calls(), xbox_display_area_calls(),
                    xbox_display_area_x(), xbox_display_area_y());
                pb_print("HORIZONTAL RANGE:%u  %u..%u\n",
                    xbox_display_h_range_calls(), xbox_display_h_start(), xbox_display_h_end());
                pb_print("VERTICAL RANGE:%u  %u..%u\n",
                    xbox_display_v_range_calls(), xbox_display_v_start(), xbox_display_v_end());
                pb_print("MODE CALLS:%u RAW:%08X BAD BITS:%u\n",
                    xbox_display_mode_calls(), xbox_display_mode_raw(), xbox_display_invalid_mode_bits());
                pb_print("PS1 MODE:%ux%u %s %s %s\n",
                    xbox_display_mode_width(), xbox_display_mode_height(),
                    xbox_display_mode_pal()?"PAL":"NTSC",
                    xbox_display_mode_rgb24()?"24BPP":"15BPP",
                    xbox_display_mode_interlace()?"INTERLACE":"NONINTERLACE");
                pb_print("DISPLAY IS A STATE RECORD, NOT VIDEO OUTPUT\n");
                pb_print("STATIC VRAM SCANOUT ON PAGE 7; NO PRIMITIVES\n");
                pb_print("\nX: PAD PAGE          START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 3) {
                pb_print("PAGE 03/40: PAD IMPORT / SDL INPUT\n\n");
                pb_print("STAGE:%d TRAP:%d IMPORT:%s\n",
                    r->step, r->trap, r->import_called ? r->import_called : "none");
                pb_print("MYPADINIT CALLS:%u MODE RAW:%08X\n",
                    xbox_pad_pad_init_calls(), xbox_pad_pad_init_mode_raw());
                pb_print("INIT SEEN:%u  SDL CONNECTED:%u\n",
                    xbox_pad_pad_seen_init(), xbox_pad_pad_connected());
                pb_print("SDL SAMPLES:%u  BUTTON MASK:%08X\n",
                    xbox_pad_pad_samples(), xbox_pad_pad_sdl_buttons());
                pb_print("SDL MASK IS HOST INPUT TELEMETRY ONLY\n");
                pb_print("NO PS1 GAMEPAD STATE OR BUTTON MAPPING YET\n");
                pb_print("PADSPOLL CALLS:%u GUARD:%u\n",
                    xbox_input_padpoll_calls(),xbox_input_padpoll_guard_reason());
                pb_print("POLL BATCH:%u/%u PEAK:%u GUEST TICK:%u\n",
                    xbox_controller_padpoll_batch(),XBOX_controller_PER_VBLANK_MAX,
                    xbox_controller_padpoll_peak(),xbox_controller_padpoll_tick());
                pb_print("POLL HOST CONNECT:%u BUTTONS:%08X\n",
                    xbox_input_padpoll_host_connected(), xbox_input_padpoll_host_buttons());
                pb_print("HOST SNAPSHOT MAY BE STALE DURING GUEST EXEC\n");
                pb_print("NO PS1 GAMEPAD STATE OR BUTTON MAPPING YET\n");
                pb_print("\nX: VSYNC PAGE       START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 4) {
                pb_print("PAGE 04/40: VSYNC IMPORT / FRAME TIMING\n\n");
                pb_print("STAGE:%d TRAP:%d IMPORT:%s\n",
                    r->step, r->trap, r->import_called ? r->import_called : "none");
                pb_print("VSYNC CALLS:%u  QUERIES:%u  WAITS:%u\n",
                    xbox_sync_vsync_calls(), xbox_sync_vsync_query_calls(),
                    xbox_sync_vsync_wait_calls());
                pb_print("HOST VBLANK WAITS:%u / %u\n",
                    xbox_sync_vsync_waited_vblanks(), XBOX_sync_MAX_WAITED_VBLANKS);
                pb_print("LAST MODE RAW:%08X  RETURN:%u\n",
                    xbox_sync_vsync_last_mode(), xbox_sync_vsync_last_return());
                pb_print("GUARD REASON:%u (0=OK 1=BUDGET 2=LONG)\n",
                    xbox_sync_vsync_guard_reason());
                pb_print("3=NO HOOKS 4=EXCESS QUERIES\n");
                pb_print("APPROX COUNTER / REAL XBOX VBLANK WAITS\n");
                pb_print("STATIC VRAM VIEW; G3 CPU RASTER NOW ACTIVE\n");
                pb_print("\nX: OVERLAY PAGE     START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 5) {
                pb_print("PAGE 05/40: OVERLAY IMAGE LOAD\n\n");
                pb_print("STAGE:%d TRAP:%d IMPORT:%s\n",
                    r->step, r->trap, r->import_called ? r->import_called : "none");
                pb_print("CALLS:%u OK:%u REJECT:%u MAX:%u\n",
                    xbox_overlay_overlay_calls(), xbox_overlay_overlay_successes(),
                    xbox_overlay_overlay_rejections(), XBOX_overlay_MAX_OVERLAY_CALLS);
                pb_print("LAST SLOT:%u  DST:%08X  RETURN:%u\n",
                    xbox_overlay_overlay_last_slot(), xbox_overlay_overlay_last_dst(),
                    xbox_overlay_overlay_last_result());
                pb_print("OVERLAY INDEX:%d  BASE:%08X  SIZE:%u\n",
                    xbox_overlay_overlay_last_index(), xbox_overlay_overlay_last_vram(),
                    xbox_overlay_overlay_last_size());
                pb_print("RANGES:%u COPIED:%u CLEARED:%u BYTES\n",
                    xbox_overlay_overlay_last_ranges(), xbox_overlay_overlay_last_copied(),
                    xbox_overlay_overlay_last_cleared());
                pb_print("NAME:%.54s\n", xbox_overlay_overlay_last_name());
                pb_print("REASON:%u 0=OK 1=MISSING 2=DST 3=RANGES\n",
                    xbox_overlay_overlay_last_reason());
                pb_print("4=ADDRESS 5=BUDGET (TRAP)\n");
                pb_print("USES EMBEDDED OVERLAY DATA, NOT WAD DECODE\n");
                pb_print("NO NV2A GAME RENDERING / PS1 PAD MAPPING YET\n");
                pb_print("\nX: VRAM SNAPSHOT PAGE    START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 6) {
                /* Read-only PS1 VRAM sampling AFTER the intentional guest trap.
                   No guest execution, graphics primitives or extra RAM. */
                uint32_t gx, gy;
                if(xbox_focus_dirty) xbox_focus_rebuild();
                pb_print("PAGE 06/40: VRAM ZOOM / AVERAGING (NOT LIVE)\n");
                pb_print("MODE:%ux%u %s  AREA:%u,%u  ZOOM:%ux\n",
                    xbox_display_mode_width(), xbox_display_mode_height(),
                    xbox_display_mode_rgb24()?"RGB24":"RGB555",
                    xbox_display_area_x(), xbox_display_area_y(), 1u<<xbox_focus_zoom_level);
                pb_print("VIEW:%u,%u %ux%u  GRID:%u NONBLACK:%u\n",
                    xbox_focus_cached_view.x,xbox_focus_cached_view.y,
                    xbox_focus_cached_view.width,xbox_focus_cached_view.height,
                    xbox_focus_cached_probe.sampled,xbox_focus_cached_probe.nonblack);
                pb_print("HASH:%08X INVALID:%u\n",
                    xbox_focus_cached_probe.checksum,xbox_focus_cached_probe.invalid);
                pb_print("A:ZOOM DPAD:PAN B:RESET X:NEXT Y:SAVE BMP TO E:\n");
                pb_print("SAVE:%d  BYTES:%u  NONBLACK:%u  REASON:%u\n",
                    xbox_control_save_status,xbox_control_save_stats.bytes_written,
                    xbox_control_save_stats.nonblack_pixels,xbox_control_save_stats.reason);
                pb_print("9-PT AVERAGE; X=FRAMEBUFFER OUTPUT NEXT\n");
                if (!xbox_focus_cached_probe.invalid)
                    for (gy=0; gy<XBOX_preview_PREVIEW_ROWS; ++gy)
                      for (gx=0; gx<XBOX_preview_PREVIEW_COLS; ++gx) {
                          uint32_t c=xbox_focus_pixels[gy*XBOX_preview_PREVIEW_COLS+gx];
                          pb_fill((int)(gx*16u),(int)(147u+gy*10u),16,10,c);
                      }
            } else if (xbox_debug_detail_page == 8) {
                pb_print("PAGE 08/40: LIVE FRAME PROBE (EXPERIMENTAL)\n\n");
                pb_print("STAGE:%d  TRAP:%d  IMPORT:%s\n",
                    r->step,r->trap,r->import_called?r->import_called:"none");
                pb_print("VSYNC WAIT TICKS:%u  EVERY:%u\n",
                    xbox_resume_live_stats.ticks,XBOX_resume_LIVE_INTERVAL);
                pb_print("ATTEMPTS:%u  PRESENTED:%u  CHANGES:%u\n",
                    xbox_resume_live_stats.attempts,xbox_resume_live_stats.submitted,
                    xbox_resume_live_stats.changed);
                pb_print("FAILURES:%u  DISABLED:%u  LAST REASON:%u\n",
                    xbox_resume_live_stats.failures,xbox_resume_live_stats.disabled,
                    xbox_resume_live_stats.last_reason);
                pb_print("LAST SOURCE HASH:%08X  HASH VALID:%u\n",
                    xbox_resume_live_stats.last_hash,xbox_resume_live_stats.has_hash);
                pb_print("VSYNC GUARD:%u  TOTAL VBLANKS:%u/%u\n",
                    xbox_sync_vsync_guard_reason(),xbox_sync_vsync_waited_vblanks(),
                    XBOX_sync_MAX_WAITED_VBLANKS);
                pb_print("XBOX_coop COOPERATIVE GUEST, SEE PAGE 10\n");
                pb_print("NO PS1 PRIMITIVE RENDERING OR PS1 PAD MAP\n");
                pb_print("\nX: FILE/LOG PAGE  START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 9) {
                pb_print("PAGE 09/40: FILE / LOG TRACE\n\n");
                pb_print("STAGE:%d  TRAP:%d  IMPORT:%s\n",
                    r->step, r->trap, r->import_called ? r->import_called : "none");
                pb_print("FILE OP:%s RESULT:%d OPENS:%u\n",
                    xbox_file_last_operation(), xbox_file_last_status(), xbox_file_open_count());
                pb_print("PATH: %.58s\n", xbox_file_last_path());
                pb_print("MODE:%s READ:%u BYTES\n",
                    xbox_file_last_mode(), xbox_file_read_bytes());
                pb_print("HOST WRITE:%u CALLS %u BYTES\n",
                    xbox_write_write_calls(), xbox_write_write_bytes());
                pb_print("LAST WRITE:%.58s\n", xbox_write_write_last());
                pb_print("LOG COUNT:%u LEVEL:%u\n",
                    xbox_logging_log_count(), xbox_logging_log_level());
                pb_print("LAST LOG:%.55s\n", xbox_logging_last_log());
                pb_print("GUEST CHECKS:%u  INVALID:%u\n",
                    xbox_debug_checked_count(), xbox_debug_invalid_count());
                if (xbox_debug_invalid_count())
                    pb_print("BAD PTR:%08X BYTES:%u\n",
                        xbox_debug_bad_addr(), xbox_debug_bad_len());
                pb_print("\nX: COOP PAGE    START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 10) {
                pb_print("PAGE 10/40: COOPERATIVE EXECUTION\n\n");
                pb_print("YIELDS:%u  RESUMES:%u  FINISHED:%u\n",
                    xbox_coop_scheduler.yielded_count,xbox_coop_scheduler.resume_count,
                    xbox_coop_scheduler.finished_count);
                pb_print("THREAD ERR:%u  HANDOFF ERR:%u\n",
                    xbox_coop_scheduler.start_errors,xbox_coop_scheduler.handoff_errors);
                pb_print("RAW TRAP ENTRY HITS:%u CODE:%u\n",
                    xbox_trap_trace_hits(),xbox_trap_trace_code());
                pb_print("RETURN PC:%08X ENTRY ESP:%08X\n",
                    (unsigned)xbox_trap_trace_pc(),
                    (unsigned)xbox_trap_trace_sp());
                pb_print("WRAPPER:%08X (RAW STACK AT ENTRY)\n",
                    (unsigned)xbox_trap_trace_wrapper());
                pb_print("GUEST MEM VALID FAILS:%u\n",xbox_memory_memprobe_failures());
                pb_print("BAD ADDRESS:%08X:%08X LEN:%08X:%08X\n",
                    xbox_memory_memprobe_addr_hi(),xbox_memory_memprobe_addr_lo(),
                    xbox_memory_memprobe_len_hi(),xbox_memory_memprobe_len_lo());
                pb_print("FAILED VALIDATOR RETURN PC:%08X\n",
                    (unsigned)xbox_memory_memprobe_callsite());
                pb_print("HOST UI FRAMES:%u  SCANOUT:%u  CHANGED:%u\n",
                    xbox_coop_ui_frames,xbox_coop_scanouts,xbox_coop_changes);
                pb_print("SCANOUT FAIL:%u LAST HASH:%08X\n",
                    xbox_coop_scanout_failures,xbox_coop_last_hash);
                pb_print("VSYNC GUARD:%u  VBLANKS:%u/%u\n",
                    xbox_sync_vsync_guard_reason(),xbox_sync_vsync_waited_vblanks(),
                    XBOX_sync_MAX_WAITED_VBLANKS);
                pb_print("REAL NATIVE THREAD STACK PRESERVED UNTIL GUEST TRAP\n");
                pb_print("LIMIT/IMPORT TRAP STILL ENDS GUEST; NO RESUME AFTER TRAP\n");
                pb_print("NO PS1 3D PRIMITIVES / NO PS1 PAD STATE YET\n");
                pb_print("\nX: POINTER PAGE   START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 11) {
                uint32_t n;
                pb_print("PAGE 11/40: ACTOR POINTER ORIGIN (READ-ONLY)\n\n");
                pb_print("MEMORY FAIL:%u  PTR:%08X LEN:%u\n",
                    xbox_memory_memprobe_failures(),xbox_memory_memprobe_addr_lo(),
                    xbox_memory_memprobe_len_lo());
                pb_print("CHECKED 4-BYTE CALLS:%u  MATCHED PTR:%u\n",
                    xbox_checked_count(),xbox_checked_matches());
                pb_print("PTR VALUE 80200008 LAST SEEN AT:%08X\n",
                    xbox_checked_match_source());
                pb_print("VALUE ORIGIN CALL RETURN PC:%08X\n",
                    xbox_checked_match_return_pc());
                pb_print("FIRST-RAM WINDOW +8 VALID:%u (NOT A MIRROR TEST)\n",
                    xbox_checked_canonical_valid());
                pb_print("RECENT CHECKED 4-BYTE VALUES (NEWEST FIRST):\n");
                for(n=0;n<6 && n<xbox_checked_count();++n) {
                    pb_print("-%u GUEST:%08X VALUE:%08X PC:%08X\n",n,
                        xbox_checked_sample_address(n),xbox_checked_sample_word(n),
                        xbox_checked_sample_pc(n));
                }
                pb_print("SAMPLES ARE PRE-READ OR PRE-WRITE WORD VALUES\n");
                pb_print("NO MEMORY ALIAS, BOUNDS BYPASS OR GUEST RESUME\n");
                pb_print("\nX: ACTOR FIELD PAGE   START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 12) {
                uint32_t n;
                pb_print("PAGE 12/40: ACTOR FIELD AT FAILED READ\n\n");
                pb_print("FAIL:%08X SIZE:%u FAIL PC:%08X\n",
                    xbox_memory_memprobe_addr_lo(),xbox_memory_memprobe_len_lo(),
                    (uint32_t)xbox_memory_memprobe_callsite());
                pb_print("ACTOR BASE:%08X EXPECTED FIELD PC:%08X\n",
                    xbox_actor_actor_base(),xbox_actor_target_pc());
                pb_print("FIELD +18 READS:%u EDGE-LIKE VALUES:%u\n",
                    xbox_actor_actor_reads(),xbox_actor_edge_count());
                pb_print("RECENT ACTOR FIELD PRE-READ WORDS (NEWEST FIRST):\n");
                for(n=0;n<4 && n<xbox_actor_actor_reads();++n)
                    pb_print("-%u SRC:%08X WORD:%08X PC:%08X\n",n,
                        xbox_actor_actor_addr(n),xbox_actor_actor_word(n),
                        xbox_actor_actor_pc(n));
                pb_print("LAST EDGE-LIKE WORD: %08X AT:%08X\n",
                    xbox_actor_edge_word(),xbox_actor_edge_source());
                pb_print("EDGE SOURCE PC:%08X EXACT PTR MATCHES:%u\n",
                    xbox_actor_edge_pc(),xbox_checked_matches());
                pb_print("SAMPLES BEFORE CALLER READ (NO POINTER ALTERATION)\n");
                pb_print("NO ALIAS, BOUNDS BYPASS OR RESUME AFTER TRAP\n");
                pb_print("\nX: SOURCE POINTER PAGE   START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 13) {
                uint32_t n;
                pb_print("PAGE 13/40: ACTOR POINTER SOURCE (READ-ONLY)\n\n");
                pb_print("FAIL:%08X SIZE:%u RETURN PC:%08X\n",
                    xbox_memory_memprobe_addr_lo(),xbox_memory_memprobe_len_lo(),
                    (uint32_t)xbox_memory_memprobe_callsite());
                pb_print("CHECKED SOURCE PC:%08X  FAIL PC:%08X\n",
                    xbox_image_source_pc(),xbox_image_fail_pc());
                pb_print("SOURCE SAMPLES:%u  BASE=80200000:%u\n",
                    xbox_image_source_reads(),xbox_image_boundary_reads());
                pb_print("GUEST PRE-READ WORDS AT SOURCE (NEWEST FIRST):\n");
                for(n=0;n<4 && n<xbox_image_source_reads();++n)
                    pb_print("-%u ADDR:%08X WORD:%08X PC:%08X\n",n,
                        xbox_image_source_addr(n),xbox_image_source_word(n),
                        xbox_image_source_return_pc(n));
                pb_print("STATIC CODE: SOURCE -> LOCAL -> BASE + 8\n");
                pb_print("NO GUEST BYPASS, PATCH, MIRROR OR TRAP RESUME\n");
                pb_print("\nX: ACTOR PATH PAGE   START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 14) {
                pb_print("PAGE 14/40: ACTOR EXECUTION PATH (READ-ONLY)\n\n");
                pb_print("ACTOR HELPER CALLS:%u (ENTRY NOT DIRECTLY HOOKED)\n",
                    xbox_probe_actor_helpers());
                pb_print("VALID:%u CHECKED:%u INVALID:%u BAD CHECKED:%u\n",
                    xbox_probe_valid_hits(),xbox_probe_checked_hits(),
                    xbox_probe_invalid_hits(),xbox_probe_bad_checked_hits());
                pb_print("FIRST VALID+4C:%u  SOURCE+BE6:%u FIELD+27F9:%u\n",
                    xbox_probe_entry_near_hits(),xbox_probe_source_hits(),
                    xbox_probe_field_hits());
                pb_print("FAIL VALID+308D:%u  SOURCE READS:%u\n",
                    xbox_probe_fail_site_hits(),xbox_image_source_reads());
                pb_print("FIRST PC:%08X LAST PC:%08X\n",
                    xbox_probe_first_pc(),xbox_probe_last_pc());
                pb_print("FIRST TICK:%u LAST TICK:%u LAST ADDR:%08X\n",
                    xbox_probe_first_tick(),xbox_probe_last_tick(),xbox_probe_last_addr());
                pb_print("VBLANK BINS: 0-79 / 80-119 / 120-239 / 240-359 / 360+\n");
                pb_print("VALID:   %u %u %u %u %u\n",
                    xbox_probe_bucket_valid(0),xbox_probe_bucket_valid(1),
                    xbox_probe_bucket_valid(2),xbox_probe_bucket_valid(3),
                    xbox_probe_bucket_valid(4));
                pb_print("CHECKED: %u %u %u %u %u\n",
                    xbox_probe_bucket_checked(0),xbox_probe_bucket_checked(1),
                    xbox_probe_bucket_checked(2),xbox_probe_bucket_checked(3),
                    xbox_probe_bucket_checked(4));
                pb_print("FINAL VBLANKS:%u/%u  TRAP:%d  MEM FAILS:%u\n",
                    xbox_sync_vsync_waited_vblanks(),XBOX_sync_MAX_WAITED_VBLANKS,
                    xbox_guest_report()->trap,xbox_memory_memprobe_failures());
                pb_print("NO GUEST MUTATION / BOUNDS BYPASS / FRAME RESUME\n");
                pb_print("\nX: VSYNC CALLERS PAGE   START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 15) {
                uint32_t k;
                pb_print("PAGE 15/40: GUEST VSYNC CALLERS (READ-ONLY)\n\n");
                pb_print("CALLS:%u  QUERIES:%u  NONQUERY:%u\n",
                    xbox_vsync_calls(),xbox_vsync_queries(),xbox_vsync_wait_modes());
                pb_print("FIRST PC:%08X TICK:%u\n",xbox_vsync_first_pc(),xbox_vsync_first_tick());
                pb_print("LAST PC:%08X TICK:%u MODE:%08X\n",
                    xbox_vsync_last_pc(),xbox_vsync_last_tick(),xbox_vsync_last_mode());
                pb_print("GUARD PC:%08X REASON:%u  VBLANK:%u/%u\n",
                    xbox_vsync_guard_pc(),xbox_vsync_guard_reason(),
                    xbox_sync_vsync_waited_vblanks(),XBOX_sync_MAX_WAITED_VBLANKS);
                pb_print("TICK BINS 0-79 / 80-119 / 120-239 / 240-359 / 360+\n");
                pb_print("CALLS: %u %u %u %u %u\n",
                    xbox_vsync_bin(0),xbox_vsync_bin(1),xbox_vsync_bin(2),
                    xbox_vsync_bin(3),xbox_vsync_bin(4));
                pb_print("FIRST %u DISTINCT GUEST RETURN PCs (COUNTS):\n",
                    xbox_vsync_site_count());
                for(k=0;k<xbox_vsync_site_count();++k)
                    pb_print("%u: %08X (%u)\n",k,xbox_vsync_site_pc(k),xbox_vsync_site_hits(k));
                pb_print("OTHER CALLS AFTER SIX SITES:%u  TRAP:%d\n",
                    xbox_vsync_overflow(),xbox_guest_report()->trap);
                pb_print("READ-ONLY CALLER TRACE, NO PS1 GPU OR INPUT\n");
                pb_print("\nX: EXTENDED VSYNC PAGE   START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 16) {
                pb_print("PAGE 16/40: EXTENDED BOUNDED VSYNC\n\n");
                pb_print("GUEST WAITED:%u/%u VBLANKS  GUARD:%u\n",
                    xbox_sync_vsync_waited_vblanks(),XBOX_sync_MAX_WAITED_VBLANKS,
                    xbox_sync_vsync_guard_reason());
                pb_print("CALLS:%u QUERIES:%u WAIT-MODE:%u\n",
                    xbox_vsync_calls(),xbox_vsync_queries(),xbox_vsync_wait_modes());
                pb_print("FIRST PC:%08X  LAST PC:%08X\n",
                    xbox_vsync_first_pc(),xbox_vsync_last_pc());
                pb_print("GUARD PC:%08X REASON:%u  TRAP:%d\n",
                    xbox_vsync_guard_pc(),xbox_vsync_guard_reason(),xbox_guest_report()->trap);
                pb_print("ACTOR HELPERS:%u  INVALID:%u  MEM FAILS:%u\n",
                    xbox_probe_actor_helpers(),xbox_probe_invalid_hits(),
                    xbox_memory_memprobe_failures());
                pb_print("HOST SCANOUT:%u CHANGES:%u LAST HASH:%08X\n",
                    xbox_coop_scanouts,xbox_coop_changes,xbox_coop_last_hash);
                pb_print("PS1 DISPLAY:%ux%u  OVERLAY OPENS:%u\n",
                    xbox_display_mode_width(),xbox_display_mode_height(),xbox_file_open_count());
                pb_print("XBOX_budget CAP ONLY; PS1 3D/PAD NOT IMPLEMENTED\n");
                pb_print("NO MEMORY ALIASES, NO RESUME AFTER GUEST TRAP\n");
                pb_print("\nX: BOUNDARY PAGE   START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 17) {
                /* Snapshot of the trapped run. This is entirely read-only:
                   the existing invalid range remains invalid, and the guest
                   cannot resume after the original trap. */
                uint64_t failed_addr=((uint64_t)xbox_memory_memprobe_addr_hi()<<32)
                                      | xbox_memory_memprobe_addr_lo();
                uint64_t failed_size=((uint64_t)xbox_memory_memprobe_len_hi()<<32)
                                      | xbox_memory_memprobe_len_lo();
                uint32_t physical=0u, canonical=0u;
                uint32_t source=xbox_image_source_reads()?xbox_image_source_word(0):0u;
                uint32_t source_addr=xbox_image_source_reads()?xbox_image_source_addr(0):0u;
                int mirror=xbox_boundary_mirror_candidate(failed_addr,failed_size,
                                                    &physical,&canonical);
                int chain=xbox_image_source_reads() &&
                          xbox_boundary_actor_plus8(failed_addr,failed_size,source);
                pb_print("PAGE 17/40: FAILED ACTOR POINTER / RAM BOUNDARY\n\n");
                pb_print("TRAP:%d  MEM FAILS:%u  VBLANK:%u/%u\n",
                    r->trap,xbox_memory_memprobe_failures(),
                    xbox_sync_vsync_waited_vblanks(),XBOX_sync_MAX_WAITED_VBLANKS);
                pb_print("FAIL ADDRESS:%08X:%08X LENGTH:%08X:%08X\n",
                    xbox_memory_memprobe_addr_hi(),xbox_memory_memprobe_addr_lo(),
                    xbox_memory_memprobe_len_hi(),xbox_memory_memprobe_len_lo());
                pb_print("VALIDATOR RETURN PC:%08X  ACTOR BASE:%08X\n",
                    (uint32_t)xbox_memory_memprobe_callsite(),xbox_actor_actor_base());
                pb_print("EXPECTED FAIL CALLER (ACTOR+308D):%08X\n",
                    xbox_image_fail_pc());
                pb_print("SOURCE SAMPLES:%u  LAST WORD:%08X\n",
                    xbox_image_source_reads(),source);
                pb_print("LATEST SOURCE GUEST ADDRESS:%08X\n",source_addr);
                pb_print("BASE+8 EXPLAINS FAIL:%u  FIELD READS:%u\n",
                    (unsigned)chain,xbox_actor_actor_reads());
                pb_print("MIRROR WINDOW CANDIDATE:%u PHYS:%08X\n",
                    (unsigned)mirror,physical);
                pb_print("CANONICAL KSEG0 CANDIDATE:%08X\n",canonical);
                if(failed_addr == UINT64_C(0x80200008) && failed_size == 4u)
                    pb_print("KSEG0 +8 ORIGINAL VALIDATOR:%u\n",
                        xbox_checked_canonical_valid());
                pb_print("WARNING: CANDIDATE IS NOT PROOF OF INTENT\n");
                pb_print("0x80200000 MAY INSTEAD BE A SENTINEL / BAD PTR\n");
                pb_print("NO RAM ALIAS, POINTER PATCH, BYPASS OR RESUME\n");
                pb_print("\nX: CONTEXT PAGE   START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 18) {
                pb_print("PAGE 18/40: ACTOR POINTER CONTEXT (READ-ONLY)\n\n");
                pb_print("TRAP:%d MEM FAILS:%u  VBLANK:%u/%u\n",
                    xbox_guest_report()->trap,xbox_memory_memprobe_failures(),
                    xbox_sync_vsync_waited_vblanks(),XBOX_sync_MAX_WAITED_VBLANKS);
                pb_print("SOURCE SAMPLES:%u  SNAP:%u  TICK:%u\n",
                    xbox_context_context_count(),xbox_context_context_seen(),
                    xbox_context_context_tick());
                pb_print("SRC:%08X  WORD:%08X  PC:%08X\n",
                    xbox_context_context_addr(),xbox_context_context_value(),
                    xbox_context_context_pc());
                pb_print("NEIGHBOUR WINDOW VALID:%u\n",xbox_context_context_window_ok());
                pb_print("SRC-16:%08X -12:%08X -8:%08X\n",
                    xbox_context_context_window_word(0),xbox_context_context_window_word(1),
                    xbox_context_context_window_word(2));
                pb_print("SRC-4:%08X  +0:%08X  +4:%08X\n",
                    xbox_context_context_window_word(3),xbox_context_context_window_word(4),
                    xbox_context_context_window_word(5));
                pb_print("SRC+8:%08X +12:%08X +16:%08X\n",
                    xbox_context_context_window_word(6),xbox_context_context_window_word(7),
                    xbox_context_context_window_word(8));
                pb_print("FIRST RAM WINDOW VALID:%u\n",xbox_context_context_lowram_ok());
                pb_print("80000000:%08X  +4:%08X\n",
                    xbox_context_context_lowram_word(0),xbox_context_context_lowram_word(1));
                pb_print("80000008:%08X +12:%08X\n",
                    xbox_context_context_lowram_word(2),xbox_context_context_lowram_word(3));
                pb_print("SNAPSHOT AT ACTOR READ; POINTER UNCHANGED\n");
                pb_print("RAM MIRROR VS SENTINEL NOT YET PROVEN\n");
                pb_print("NO GUEST WRITE, ALIAS, BYPASS OR RESUME\n");
                pb_print("\nX: POINTER TIMELINE PAGE  START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 19) {
                pb_print("PAGE 19/40: POINTER WORD TIMELINE (READ-ONLY)\n\n");
                pb_print("TRAP:%d  VBLANK:%u/%u  MEM FAILS:%u\n",
                    xbox_guest_report()->trap,xbox_sync_vsync_waited_vblanks(),
                    XBOX_sync_MAX_WAITED_VBLANKS,xbox_memory_memprobe_failures());
                pb_print("SOURCE:800757B0  ACTIVE:%u\n",xbox_watch_watch_active());
                pb_print("PRE-IMAGE:%08X  POST-IMAGE:%08X\n",
                    xbox_watch_watch_pre_image(),xbox_watch_watch_post_image());
                pb_print("LAST WORD:%08X  POLLS:%u CHANGES:%u\n",
                    xbox_watch_watch_last_word(),xbox_watch_watch_polls(),
                    xbox_watch_watch_changes());
                pb_print("FIRST CHANGE OLD:%08X  NEW:%08X\n",
                    xbox_watch_watch_first_old(),xbox_watch_watch_first_new());
                pb_print("FIRST CHANGE TICK:%u  DETECT PC:%08X\n",
                    xbox_watch_watch_first_tick(),xbox_watch_watch_detect_pc());
                pb_print("PREVIOUS HELPER PC:%08X\n",xbox_watch_watch_prior_pc());
                pb_print("PREVIOUS HELPER ADDR:%08X LEN:%u\n",
                    xbox_watch_watch_prior_addr(),xbox_watch_watch_prior_size());
                pb_print("TARGET-OVERLAP ACCESSORS:%u  LAST PC:%08X\n",
                    xbox_watch_watch_target_hits(),xbox_watch_watch_target_last_pc());
                pb_print("LAST OVERLAP TICK:%u  LAST CHECK TICK:%u\n",
                    xbox_watch_watch_target_last_tick(),xbox_watch_watch_last_tick());
                pb_print("ACTOR READ WORD:%08X  TICK:%u\n",
                    xbox_context_context_value(),xbox_context_context_tick());
                pb_print("PREVIOUS HELPER IS A CLUE, NOT PROOF OF WRITE\n");
                pb_print("NO GUEST WRITE, ALIAS, BYPASS OR RESUME\n");
                pb_print("\nX: TARGET ACCESS PAGE  START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 20) {
                pb_print("PAGE 20/40: TARGET WORD ACCESS INTERVALS\n\n");
                pb_print("GUEST WORD:800757B0  ACTIVE:%u\n",xbox_target_target_active());
                pb_print("PRE-IMAGE:%08X POST-IMAGE:%08X\n",
                    xbox_target_target_before_image(),xbox_target_target_post_image());
                pb_print("TARGET ACCESSES:%u  CHANGES AFTER ACCESS:%u\n",
                    xbox_target_target_total(),xbox_target_target_transitions());
                pb_print("FIRST CHANGE:%08X -> %08X  TICK:%u\n",
                    xbox_target_target_first_old(),xbox_target_target_first_new(),
                    xbox_target_target_first_tick());
                pb_print("OVERLAP PC:%08X NEXT HELPER PC:%08X\n",
                    xbox_target_target_first_origin_pc(),xbox_target_target_first_detect_pc());
                if (xbox_target_target_total()) {
                    pb_print("MOST RECENT TARGET CHECKED ACCESS:\n");
                    pb_print(" PC:%08X TICK:%u ADDR:%08X LEN:%u\n",
                        xbox_target_target_pc(0),xbox_target_target_tick(0),
                        xbox_target_target_addr(0),xbox_target_target_len(0));
                    pb_print(" BEFORE:%08X  NEXT:%08X  SEEN:%u\n",
                        xbox_target_target_pre(0),xbox_target_target_next(0),
                        xbox_target_target_next_seen(0));
                    pb_print(" NEXT PC:%08X TICK:%u\n",
                        xbox_target_target_next_pc(0),xbox_target_target_next_tick(0));
                }
                if (xbox_target_target_total()>1) {
                    pb_print("PREVIOUS TARGET CHECKED ACCESS:\n");
                    pb_print(" PC:%08X TICK:%u ADDR:%08X LEN:%u\n",
                        xbox_target_target_pc(1),xbox_target_target_tick(1),
                        xbox_target_target_addr(1),xbox_target_target_len(1));
                    pb_print(" BEFORE:%08X NEXT:%08X SEEN:%u\n",
                        xbox_target_target_pre(1),xbox_target_target_next(1),
                        xbox_target_target_next_seen(1));
                    pb_print(" NEXT PC:%08X TICK:%u\n",
                        xbox_target_target_next_pc(1),xbox_target_target_next_tick(1));
                }
                pb_print("READ-ONLY: INTERVAL NOT DEFINITIVE WRITER\n");
                pb_print("NO GUEST WRITE, RAM MIRROR OR TRAP BYPASS\n");
                pb_print("\nX: ORIGIN PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 21) {
                pb_print("PAGE 21/40: GAMESTATE DRAW SOURCE -> DEST\n\n");
                pb_print("CODE: GAMESTATE DRAW %08X STORE:%08X\n",
                    xbox_origin_draw_base(),xbox_origin_store_pc());
                pb_print("SRC PC:%08X DST PC:%08X NEXT:%08X\n",
                    xbox_origin_source_pc(),xbox_origin_destination_pc(),xbox_origin_after_pc());
                pb_print("CALLS SOURCE:%u DEST:%u COMPLETE:%u CHANGED:%u\n",
                    xbox_origin_source_count(),xbox_origin_destination_count(),
                    xbox_origin_completed_count(),xbox_origin_changed_count());
                pb_print("LATEST SOURCE AT:%08X WORD:%08X TICK:%u\n",
                    xbox_origin_source_addr(),xbox_origin_source_word(),xbox_origin_source_tick());
                pb_print("LATEST DEST AT:%08X BEFORE:%08X AFTER:%08X\n",
                    xbox_origin_destination_addr(),xbox_origin_destination_before(),
                    xbox_origin_destination_after());
                pb_print("FIRST CHANGED RECORD:%u TICK:%u\n",
                    xbox_origin_first_captured(),xbox_origin_first_tick());
                pb_print("FIRST SRC:%08X WORD:%08X\n",
                    xbox_origin_first_source_addr(),xbox_origin_first_source_word());
                pb_print("FIRST DST BEFORE:%08X AFTER:%08X\n",
                    xbox_origin_first_destination_before(),
                    xbox_origin_first_destination_after());
                pb_print("SOURCE IS A PRE-READ WORD; NOT PROOF OF VALID POINTER\n");
                pb_print("READ-ONLY: NO ALIAS, PATCH OR TRAP RESUME\n");
                pb_print("\nX: SOURCE HISTORY PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 22) {
                pb_print("PAGE 22/40: 80076F50 SOURCE HISTORY\n\n");
                pb_print("WATCH ACTIVE:%u  NOW:%08X\n",
                    xbox_dispatch_source_active(),xbox_dispatch_source_latest());
                pb_print("BEFORE IMAGE:%08X  AFTER IMAGE:%08X\n",
                    xbox_dispatch_source_pre_image(),xbox_dispatch_source_post_image());
                pb_print("CHECKS:%u  OVERLAPS:%u  CHANGES:%u\n",
                    xbox_dispatch_source_checks(),xbox_dispatch_source_overlaps(),
                    xbox_dispatch_source_changes());
                pb_print("FIRST CHANGE:%u ORIGIN:%u TICK:%u\n",
                    xbox_dispatch_source_first_seen(),xbox_dispatch_source_first_origin(),
                    xbox_dispatch_source_first_tick());
                pb_print("FIRST WORD:%08X -> %08X\n",
                    xbox_dispatch_source_first_old(),xbox_dispatch_source_first_new());
                pb_print("PREV CHECK PC:%08X NEXT PC:%08X\n",
                    xbox_dispatch_source_first_prev_pc(),
                    xbox_dispatch_source_first_detect_pc());
                pb_print("PREV ADDR:%08X LEN:%u OVERLAP:%u\n",
                    xbox_dispatch_source_first_prev_addr(),
                    xbox_dispatch_source_first_prev_len(),
                    xbox_dispatch_source_first_overlap());
                pb_print("LAST SOURCE CHECK PC:%08X TICK:%u\n",
                    xbox_dispatch_source_last_overlap_pc(),
                    xbox_dispatch_source_last_overlap_tick());
                pb_print("ADDR:%08X LEN:%u WORD:%08X\n",
                    xbox_dispatch_source_last_overlap_addr(),
                    xbox_dispatch_source_last_overlap_len(),
                    xbox_dispatch_source_last_overlap_word());
                pb_print("ORIGIN 1=IMAGE 2=GUEST-EXEC INTERVAL\n");
                pb_print("HELPER INTERVAL IS NOT PROOF OF WRITER\n");
                pb_print("READ ONLY; NO ALIAS OR BYPASS\n");
                pb_print("\nX: NATIVE PRIM PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 23) {
                pb_print("PAGE 23/40: NATIVE PRIMITIVE MEMORY\n\n");
                pb_print("MAPPING:%s  SIZE:%u KiB\n",
                         xbox_primitive_prim_ready() ? "ATTACHED" : "DISABLED",
                         (unsigned)(XBOX_primitive_PRIM_BYTES / 1024u));
                pb_print("FRAME 0: 80200000..8027FFFF (512 KiB)\n");
                pb_print("FRAME 1: 80280000..802FFFFF (512 KiB)\n");
                pb_print("TRANSLATION REQUESTS:%u\n", xbox_primitive_prim_requests());
                pb_print("FIRST:%08X  LAST:%08X\n",
                         xbox_primitive_prim_first(), xbox_primitive_prim_last());
                pb_print("VBLANKS:%u/%u  VSYNC GUARD:%u\n",
                         xbox_sync_vsync_waited_vblanks(),
                         XBOX_sync_MAX_WAITED_VBLANKS,
                         xbox_sync_vsync_guard_reason());
                pb_print("TRAP CODE:%u  MEM FAILS:%u\n",
                         xbox_trap_trace_code(), xbox_memory_memprobe_failures());
                pb_print("BAD GUEST:%08X  LEN:%08X\n",
                         xbox_memory_memprobe_addr_lo(), xbox_memory_memprobe_len_lo());
                pb_print("2 MiB PS1 RAM REMAINS SEPARATE\n");
                pb_print("NO PHYSICAL MIRRORS OR SAFETY BYPASS\n");
                pb_print("OTHER UNSUPPORTED IMPORTS CAN STILL TRAP\n");
                pb_print("\nX: GPU STATE PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 24) {
                Xbox_state_GpuState g=xbox_state_gpu_snapshot();
                pb_print("PAGE 24/40: GPU DRAW STATE IMPORTS\n\n");
                pb_print("START:%u  END:%u  OFFSET:%u\n",
                         g.start_calls,g.end_calls,g.offset_calls);
                pb_print("TEXPAGE:%u  WINDOW:%u\n",
                         g.texpage_calls,g.window_calls);
                pb_print("AREA START: %08X,%08X\n",g.area_x0,g.area_y0);
                pb_print("AREA END:   %08X,%08X\n",g.area_x1,g.area_y1);
                pb_print("DRAW OFFSET: %08X,%08X\n",g.offset_x,g.offset_y);
                pb_print("TEXPAGE MODE: %08X\n",g.texpage_mode);
                pb_print("TEX WINDOW: %08X,%08X %08X,%08X\n",
                         g.win_x,g.win_y,g.win_w,g.win_h);
                pb_print("BAD AREA COORDS:%u  BAD WINDOW SIZES:%u\n",
                         g.bad_area_coords,g.bad_window_dims);
                pb_print("GUEST TRAP:%d  IMPORT:%s\n",
                         xbox_guest_report()->trap,
                         xbox_guest_report()->import_called ? xbox_guest_report()->import_called : "none");
                pb_print("GPU STATE SNAPSHOT; F3+G3+G4+GT4+GT3+ALPHA F4 VRAM DRAW\n");
                pb_print("NO PS1 PAD IMPLEMENTATION OR TRAP BYPASS\n");
                pb_print("\nX: GPU STATE PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 25) {
                Xbox_packet_Packet p=xbox_packet_packet_first();
                pb_print("PAGE 25/40: FIRST GP0 PRIMITIVE PACKET\n\n");
                pb_print("PUSH CALLS:%u INVALID:%u EMPTY:%u\n",
                        xbox_packet_packet_calls(),xbox_packet_packet_invalid(),xbox_packet_packet_empty());
                pb_print("FIRST WASM OFFSET:%08X MAX WORDS:%u\n",p.address,p.max_words);
                pb_print("BOUND WORDS:%u READ:%u VALID:%u\n",p.bounded_words,p.sampled_words,p.valid);
                pb_print("GP0 WORD0:%08X OPCODE:%02X FAMILY:%u\n",
                        p.sample[0],p.opcode,p.family);
                pb_print("WORDS 0-2: %08X %08X %08X\n",p.sample[0],p.sample[1],p.sample[2]);
                pb_print("WORDS 3-5: %08X %08X %08X\n",p.sample[3],p.sample[4],p.sample[5]);
                pb_print("WORDS 6-9: %08X %08X %08X %08X\n",p.sample[6],p.sample[7],p.sample[8],p.sample[9]);
                pb_print("TEXPAGE PTR:%08X WORD:%08X VALID:%u\n",
                        xbox_packet_texmode_pointer(),xbox_packet_texmode_value(),xbox_packet_texmode_valid());
                pb_print("GPU STATE HAS REAL TEXPAGE VALUE, NOT PTR\n");
                pb_print("SUPPORTED GP0 20+30+38+3C+34+2A IN PS1 VRAM\n");
                pb_print("NO SILENT GEOMETRY DROP / NO RAM ALIAS\n");
                pb_print("\nX: GUEST BRIDGE PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 26) {
                Xbox_bridge_BridgeStats b=xbox_bridge_bridge_snapshot();
                pb_print("PAGE 26/40: SEGMENTED WASM GUEST IMPORTS\n\n");
                pb_print("TEXPAGE CALLS:%u VALID:%u REJECTED:%u\n",
                         b.tex_attempts,b.tex_valid,b.tex_rejects);
                pb_print("TEXPAGE GUEST PTR:%08X\n",b.tex_last_addr);
                pb_print("TEXPAGE WORD:%08X\n",xbox_packet_texmode_value());
                pb_print("PACKET CALLS:%u VALID:%u REJECTED:%u\n",
                         b.packet_attempts,b.packet_valid,b.packet_rejects);
                pb_print("PACKET GUEST PTR:%08X WORD CAP:%u\n",
                         b.packet_last_addr,b.packet_last_bounded_words);
                pb_print("WASM STACK: 01800000..01FFFFFF (8 MiB)\n");
                pb_print("BRIDGE USES EXISTING GUEST VALIDATOR\n");
                pb_print("F3+G3+G4+GT4+GT3+F4-ALPHA; OTHERS TRAP\n");
                pb_print("NO PS1 RAM ALIAS OR UNSAFE READS\n");
                pb_print("\nX: VRAM RASTER PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 28) {
                Xbox_write_GpuStats r=xbox_write_gpu_snapshot();
                uint16_t actual=r.wrote_pixels ? xbox_vram_pixel(r.last_x,r.last_y):0u;
                pb_print("PAGE 28/40: GP0 F3+G3+G4+GT4 PS1 VRAM\n\n");
                pb_print("CALLS:%u ACCEPTED:%u WORDS:%u ERRORS:%u\n",
                    r.calls,r.accepted,r.consumed_words,r.failures);
                pb_print("SOURCE:%08X MAX:%u LAST OPCODE:%02X\n",
                    r.last_guest_addr,r.last_max_words,r.last_opcode);
                pb_print("RASTER PIXELS:%u DEGENERATE:%u CLIPPED:%u\n",
                    r.pixels,r.degenerate,r.clipped);
                pb_print("FIRST PIXEL:%u,%u LAST PIXEL:%u,%u\n",
                    r.first_x,r.first_y,r.last_x,r.last_y);
                pb_print("RGB555 WRITE:%04X REAL VRAM READ:%04X\n",
                    r.last_rgb555,actual);
                pb_print("STATUS:%u  GUEST TRAP:%u\n",
                    r.last_error,xbox_trap_trace_code());
                pb_print("F3 G3 G4 GT4 WRITE SHARED PS1 VRAM\n");
                pb_print("LOAD/STORE/MOVE AND PAGE 07 SEE SAME VRAM\n");
                pb_print("CPU IMMEDIATE; F3=4 G3=6 G4=8 GT4=12 WORDS\n");
                pb_print("OTHER GP0 COMMANDS TRAP, NOT DROPPED\n");
                pb_print("NO RAM ALIAS / STOCK XBOX 64 MiB\n");
                pb_print("\nX: F3/G3 STATS PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 29) {
                Xbox_write_GpuStats r=xbox_write_gpu_snapshot();
                pb_print("PAGE 29/40: GP0 20 F3 + 30 G3\n\n");
                pb_print("OPAQUE F3 (0x20):%u  GOURAUD G3 (0x30):%u\n",
                    xbox_render_f3_count(),xbox_render_g3_count());
                pb_print("TOTAL ACCEPTED:%u  CONSUMED WORDS:%u\n",
                    r.accepted,r.consumed_words);
                pb_print("F3 PIXELS:%u  ALL PIXELS:%u\n",
                    xbox_render_f3_pixels(),r.pixels);
                pb_print("LAST SUCCESS WORD COUNT:%u\n",xbox_render_last_consumed());
                pb_print("LAST F3 GP0 COLOR:%06X\n",xbox_render_flat_rgb());
                pb_print("LAST F3 VERTEX XY WORDS: %08X %08X %08X\n",
                    xbox_render_flat_xy(0),xbox_render_flat_xy(1),xbox_render_flat_xy(2));
                pb_print("LAST OPCODE:%02X ERRORS:%u STATUS:%u\n",
                    r.last_opcode,r.failures,r.last_error);
                pb_print("GUEST TRAP:%u  MEMORY FAILS:%u\n",
                    xbox_trap_trace_code(),xbox_memory_memprobe_failures());
                pb_print("GP0 20 CONSUMES 4 WORDS, GP0 30 CONSUMES 6\n");
                pb_print("BOTH RASTER INTO SAME XBOX_vram PS1 VRAM\n");
                pb_print("OTHER GPU COMMANDS/MASKS STILL TRAP\n");
                pb_print("NO PS1 RAM MIRROR / STOCK XBOX 64 MiB\n");
                pb_print("\nX: G4 QUADS PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 30) {
                Xbox_write_GpuStats r=xbox_write_gpu_snapshot();
                uint16_t actual=r.wrote_pixels ? xbox_vram_pixel(r.last_x,r.last_y):0u;
                pb_print("PAGE 30/40: GP0 38 GOURAUD QUADS\n\n");
                pb_print("F3 (0x20):%u  G3 (0x30):%u  G4 (0x38):%u\n",
                    xbox_render_f3_count(),xbox_render_g3_count(),xbox_surface_quad_count());
                pb_print("ACCEPTED:%u WORDS:%u PIXELS:%u\n",
                    r.accepted,r.consumed_words,r.pixels);
                pb_print("G4 PIXELS:%u  G4 DEGENERATE PARTS:%u\n",
                    xbox_surface_quad_pixels(),xbox_surface_quad_degenerate());
                pb_print("LAST OPCODE:%02X LAST WORDS:%u ERROR:%u\n",
                    r.last_opcode,xbox_render_last_consumed(),r.last_error);
                pb_print("LAST G4 RGB: %06X %06X %06X %06X\n",
                    xbox_surface_quad_rgb(0),xbox_surface_quad_rgb(1),
                    xbox_surface_quad_rgb(2),xbox_surface_quad_rgb(3));
                pb_print("LAST G4 XY : %08X %08X\n",
                    xbox_surface_quad_xy(0),xbox_surface_quad_xy(1));
                pb_print("             %08X %08X\n",
                    xbox_surface_quad_xy(2),xbox_surface_quad_xy(3));
                pb_print("LAST RGB555:%04X READBACK:%04X\n",
                    r.last_rgb555,actual);
                pb_print("TRAP:%u MEMORY FAILS:%u\n",
                    xbox_trap_trace_code(),xbox_memory_memprobe_failures());
                pb_print("GP0 38 = 8 WORDS; TWO SHADED TRIANGLES\n");
                pb_print("SHARED XBOX_vram VRAM; NO GPU ACCELERATION\n");
                pb_print("UNSUPPORTED OPCODES/MASKS STILL TRAP\n");
                pb_print("RETAIL XBOX 64 MiB / NO RAM MIRROR\n");
                pb_print("\nX: TEXTURED QUADS PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 31) {
                Xbox_write_GpuStats r=xbox_write_gpu_snapshot();
                uint16_t actual=r.wrote_pixels?xbox_vram_pixel(r.last_x,r.last_y):0u;
                pb_print("PAGE 31/40: GP0 3C TEXTURED GOURAUD QUAD\n\n");
                pb_print("F3:%u G3:%u G4:%u GT4:%u\n",
                    xbox_render_f3_count(),xbox_render_g3_count(),
                    xbox_surface_quad_count(),xbox_texture_gt4_count());
                pb_print("TOTAL ACCEPTED:%u WORDS:%u PIXELS:%u\n",
                    r.accepted,r.consumed_words,r.pixels);
                pb_print("GT4 PIXELS:%u TRANSPARENT:%u\n",
                    xbox_texture_gt4_pixels(),xbox_texture_gt4_transparent());
                pb_print("LAST GP0:%02X LAST WORDS:%u ERROR:%u\n",
                    r.last_opcode,xbox_render_last_consumed(),r.last_error);
                pb_print("LAST GT4 TPAGE:%04X CLUT:%04X DEPTH:%u\n",
                    xbox_texture_gt4_tpage(),xbox_texture_gt4_clut(),xbox_texture_gt4_depth());
                pb_print("LAST UV: %04X %04X %04X %04X\n",
                    xbox_texture_gt4_uv(0),xbox_texture_gt4_uv(1),
                    xbox_texture_gt4_uv(2),xbox_texture_gt4_uv(3));
                pb_print("VRAM RGB555:%04X READBACK:%04X\n",
                    r.last_rgb555,actual);
                pb_print("GUEST TRAP:%u MEM FAILS:%u\n",
                    xbox_trap_trace_code(),xbox_memory_memprobe_failures());
                pb_print("GP0 3C = 12 WORDS; SHADED 4/8/15-BIT TEXTURE\n");
                pb_print("SHARED XBOX_vram VRAM / APPROX PS1 RASTER\n");
                pb_print("TEXTURE WINDOW / MASK / OTHER GP0 STILL TRAP\n");
                pb_print("STOCK XBOX 64 MiB; NO RAM ALIAS\n");
                pb_print("\nX: BOOT PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 32) {
                Xbox_write_GpuStats r=xbox_write_gpu_snapshot();
                uint16_t actual=r.wrote_pixels?xbox_vram_pixel(r.last_x,r.last_y):0u;
                pb_print("PAGE 32/40: GP0 34 TEXTURED GOURAUD TRIANGLE\n\n");
                pb_print("F3:%u G3:%u G4:%u GT4:%u GT3:%u\n",
                    xbox_render_f3_count(),xbox_render_g3_count(),xbox_surface_quad_count(),
                    xbox_texture_gt4_count(),xbox_draw_gt3_count());
                pb_print("TOTAL ACCEPTED:%u WORDS:%u PIXELS:%u\n",
                    r.accepted,r.consumed_words,r.pixels);
                pb_print("GT3 PIXELS:%u TRANSPARENT:%u\n",
                    xbox_draw_gt3_pixels(),xbox_draw_gt3_transparent());
                pb_print("LAST GP0:%02X LAST WORDS:%u ERROR:%u\n",
                    r.last_opcode,xbox_render_last_consumed(),r.last_error);
                pb_print("LAST GT3 TPAGE:%04X CLUT:%04X DEPTH:%u\n",
                    xbox_draw_gt3_tpage(),xbox_draw_gt3_clut(),xbox_draw_gt3_depth());
                pb_print("LAST GT3 UV: %04X %04X %04X\n",
                    xbox_draw_gt3_uv(0),xbox_draw_gt3_uv(1),xbox_draw_gt3_uv(2));
                pb_print("VRAM RGB555:%04X READBACK:%04X\n",
                    r.last_rgb555,actual);
                pb_print("GUEST TRAP:%u MEM FAILS:%u\n",
                    xbox_trap_trace_code(),xbox_memory_memprobe_failures());
                pb_print("GP0 34 = 9 WORDS; SHADED 4/8/15-BIT TEXTURE\n");
                pb_print("SHARED XBOX_vram VRAM / APPROX PS1 RASTER\n");
                pb_print("TEXTURE WINDOW / MASK / OTHER GP0 STILL TRAP\n");
                pb_print("STOCK XBOX 64 MiB; NO RAM ALIAS\n");
                pb_print("\nX: ALPHA QUADS PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 33) {
                Xbox_write_GpuStats r=xbox_write_gpu_snapshot();
                uint16_t actual=r.wrote_pixels?xbox_vram_pixel(r.last_x,r.last_y):0u;
                pb_print("PAGE 33/40: GP0 2A ALPHA FLAT QUADS\n\n");
                pb_print("F3:%u G3:%u G4:%u GT4:%u GT3:%u F4A:%u\n",
                    xbox_render_f3_count(),xbox_render_g3_count(),xbox_surface_quad_count(),
                    xbox_texture_gt4_count(),xbox_draw_gt3_count(),xbox_submit_quad_count());
                pb_print("ACCEPTED:%u WORDS:%u RASTER PIXELS:%u\n",
                    r.accepted,r.consumed_words,r.pixels);
                pb_print("F4A PIXELS:%u DUPLICATE EDGE SKIPS:%u\n",
                    xbox_submit_quad_pixels(),xbox_submit_quad_duplicates());
                pb_print("F4A CLIPPED:%u DEGENERATE PARTS:%u\n",
                    xbox_submit_quad_clipped(),xbox_submit_quad_degenerate());
                pb_print("LAST OPCODE:%02X LAST WORDS:%u ERROR:%u\n",
                    r.last_opcode,xbox_render_last_consumed(),r.last_error);
                pb_print("BLEND KNOWN:%u MODE:%u ORIGIN:%u\n",
                    xbox_submit_blend_known(),xbox_submit_blend_mode(),
                    xbox_submit_blend_source());
                pb_print("LAST F4 COLOR:%06X VERTEX0:%08X\n",
                    xbox_submit_last_colour(),xbox_submit_last_xy(0));
                pb_print("LAST V1:%08X V2:%08X V3:%08X\n",
                    xbox_submit_last_xy(1),xbox_submit_last_xy(2),xbox_submit_last_xy(3));
                pb_print("LAST BLEND RGB555 BACK:%04X FG:%04X OUT:%04X\n",
                    xbox_submit_last_bg(),xbox_submit_last_fg(),xbox_submit_last_out());
                pb_print("LAST VRAM:%04X READBACK:%04X\n",
                    r.last_rgb555,actual);
                pb_print("TRAP:%u MEM FAILS:%u\n",
                    xbox_trap_trace_code(),xbox_memory_memprobe_failures());
                pb_print("GP0 2A=5 WORDS; ABR 0:(B+F)/2 1:B+F\n");
                pb_print("ABR 2:B-F 3:B+F/4; 1=TPAGE 2=GP0 E1\n");
                pb_print("APPROX PS1 BLEND; SHARED XBOX_vram VRAM\n");
                pb_print("UNSUPPORTED GPU/MASK STILL TRAPS; 64 MiB\n");
                pb_print("\nX: BATCH BUDGET PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 34) {
                Xbox_write_GpuStats r=xbox_write_gpu_snapshot();
                pb_print("PAGE 34/40: SAFE PER-FLUSH GPU BUDGET\n\n");
                pb_print("TOTAL ACCEPTED:%u / %u\n",r.accepted,x_sample_packet_limit());
                pb_print("CURRENT BATCH:%u / %u\n",xbox_queue_batch_pending(),XBOX_queue_BATCH_MAX);
                pb_print("FLUSH CHECKPOINTS:%u  LAST:%u  PEAK:%u\n",
                    xbox_queue_flush_count(),xbox_queue_batch_last(),xbox_queue_batch_peak());
                pb_print("DRAW FLUSH IMPORTS:%u  GPU ERRORS:%u\n",
                    xbox_queue_flush_calls(),r.failures);
                pb_print("LAST ERROR:%u  OPCODE:%02X  LAST WORDS:%u\n",
                    r.last_error,r.last_opcode,xbox_render_last_consumed());
                pb_print("RASTER PIXELS:%u  GPU WORDS:%u\n",
                    r.pixels,r.consumed_words);
                pb_print("VBLANKS:%u/%u  GUEST TRAP:%u\n",
                    xbox_sync_vsync_waited_vblanks(),XBOX_sync_MAX_WAITED_VBLANKS,
                    xbox_trap_trace_code());
                pb_print("MEM FAILS:%u  MASK SET:%u CHECK:%u\n",
                    xbox_memory_memprobe_failures(),xbox_mask_mask_set(),xbox_mask_mask_check());
                pb_print("BATCH RESETS ON Draw_FlushBuffer, NOT TIME\n");
                pb_print("LIFETIME AND 900-VBLANK GUARDS REMAIN\n");
                pb_print("UNSUPPORTED GPU/IMPORTS STILL TRAP\n");
                pb_print("NO SILENT POLYGON DROP OR RAM ALIAS\n");
                pb_print("STOCK XBOX 64 MiB; SHARED PS1 VRAM\n");
                pb_print("\nX: HELD FRAME PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 35) {
                pb_print("PAGE 35/40: FLASH-FREE AUTO FRAME HOLD\n\n");
                if(!xbox_hold_display_cache){
                    pb_print("CPU PREVIEW: %s\n",x_live_preview_attempted?"ALLOCATION FAILED":"UNUSED");
                }else{
                    pb_print("CACHE:%u  %ux%u  BYTES:%u\n",
                        xbox_hold_display_cache->valid,
                        XBOX_hold_HOLD_W,XBOX_hold_HOLD_H,XBOX_hold_HOLD_BYTES);
                    pb_print("CAPTURES:%u  REPLAYS:%u  REJECTED:%u\n",
                        xbox_hold_display_cache->captures,
                        xbox_hold_display_cache->replays,
                        xbox_hold_display_cache->rejected);
                    pb_print("LAST CAPTURE YIELD:%u  HASH:%08X\n",
                        xbox_hold_display_cache->last_yield,
                        xbox_hold_display_cache->last_hash);
                }
                pb_print("GUEST YIELDS:%u  UI FRAMES:%u\n",
                    xbox_coop_safe_yield_count,xbox_coop_ui_frames);
                pb_print("SCANOUTS:%u CHANGES:%u FAILURES:%u\n",
                    xbox_coop_scanouts,xbox_coop_changes,xbox_coop_scanout_failures);
                pb_print("LAST FRAME PRESERVED WHILE WORKER RUNS\n");
                pb_print("CAPTURE ONLY AT PARKED GUEST VSYNC\n");
                pb_print("REPLAY NEVER READS GAME RAM/PS1 VRAM\n");
                pb_print("1.17 MiB OF EXISTING XBOX 64 MiB RAM\n");
                pb_print("900-VBLANK + GPU BUDGET GUARDS UNCHANGED\n");
                pb_print("NO FRAME DROP / GUEST MEMORY ALIAS\n");
                pb_print("\nX: PAD POLL PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 36) {
                pb_print("PAGE 36/40: BOUNDED PAD POLL PER VBLANK\n\n");
                if(title_pad.active)pb_print("LIVE PAD POLLS:%u   NO SESSION QUOTA\n",xbox_controller_padpoll_total());
                else pb_print("PAD POLLS:%u / %u (LIFETIME GUARD)\n",
                    xbox_controller_padpoll_total(),XBOX_controller_LIFETIME_MAX);
                pb_print("CURRENT BATCH:%u / %u   PEAK:%u\n",
                    xbox_controller_padpoll_batch(),XBOX_controller_PER_VBLANK_MAX,
                    xbox_controller_padpoll_peak());
                pb_print("GUEST VSYNC TICK:%u / %u\n",
                    xbox_controller_padpoll_tick(),XBOX_sync_MAX_WAITED_VBLANKS);
                pb_print("PAD GUARD:%u   INIT:%u   CONNECTED:%u\n",
                    xbox_controller_padpoll_guard(),xbox_input_padpoll_init_seen(),
                    xbox_input_padpoll_host_connected());
                pb_print("HOST BUTTONS:%08X (TELEMETRY ONLY)\n",
                    xbox_input_padpoll_host_buttons());
                pb_print("GUARDS: 1=BURST 2=NO INIT 3=TOTAL 4=TICK\n");
                pb_print("POLL BATCH RESETS ONLY WHEN GUEST VSYNC ADVANCES\n");
                pb_print("900-VBLANK AND GPU SAFETY GUARDS UNCHANGED\n");
                pb_print("PAD IMPORT DOES NOT WRITE PS1 GAMEPAD MEMORY\n");
                pb_print("NO CONTROLLER MAPPING OR INVENTED GUEST INPUT\n");
                pb_print("LAST XBOX_hold FRAME HELD BETWEEN GUEST FRAMES\n");
                pb_print("STOCK XBOX 64 MiB / NO RAM MIRRORS\n");
                pb_print("\nX: GPU LIMITS PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 37) {
                Xbox_write_GpuStats g=xbox_write_gpu_snapshot();
                pb_print("PAGE 37/40: RAISED BOUNDED GPU EXECUTION\n\n");
                pb_print("BATCH:%u/%u  PEAK:%u\n",xbox_queue_batch_pending(),
                    XBOX_queue_BATCH_MAX,xbox_queue_batch_peak());
                pb_print("LIFETIME:%u/%u  REJECTED:%u\n",
                    g.accepted,x_sample_packet_limit(),g.failures);
                pb_print("FLUSHES:%u  LAST COMPLETED:%u\n",
                    xbox_queue_flush_count(),xbox_queue_batch_last());
                pb_print("GP0 WORDS:%u  PS1 VRAM PIXELS:%u\n",
                    g.consumed_words,g.pixels);
                pb_print("LAST GPU ERROR:%u  OPCODE:%02X\n",
                    g.last_error,g.last_opcode);
                pb_print("GUEST VBLANKS:%u/%u  GUEST TRAP:%u\n",
                    xbox_sync_vsync_waited_vblanks(),XBOX_sync_MAX_WAITED_VBLANKS,
                    xbox_trap_trace_code());
                pb_print("PAD POLLS:%u  GUARD:%u\n",
                    xbox_controller_padpoll_total(),xbox_controller_padpoll_guard());
                pb_print("GUARDS BEFORE PACKET CAPTURE / VRAM WRITE\n");
                pb_print("BATCH RESETS ON Draw_FlushBuffer ONLY\n");
                pb_print("NO UNSUPPORTED GP0 DROP OR RAM ALIAS\n");
                pb_print("FRAME HOLD + STOCK XBOX 64 MiB PRESERVED\n");
                pb_print("\nX: PERFORMANCE PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 38) {
                Xbox_timing_GpuProfile gp=xbox_timing_gpu_profile_snapshot();
                pb_print("PAGE 38/40: REAL GUEST FPS + CPU COST\n\n");
                pb_print("GUEST FPS:%u.%02u  SAMPLES:%u YIELDS:%u\n",
                    xbox_timing_perf.fps_x100/100u,xbox_timing_perf.fps_x100%100u,
                    xbox_timing_perf.times_count,xbox_timing_perf.last_yield);
                pb_print("LAST WORK:%u MS  PEAK:%u MS\n",
                    xbox_timing_perf.work_last_ms,xbox_timing_perf.work_peak_ms);
                pb_print("WORK FRAMES:%u  AVG:%u MS\n",
                    xbox_timing_perf.work_frames,
                    xbox_timing_perf.work_frames?
                    (unsigned)(xbox_timing_perf.work_total_ms/xbox_timing_perf.work_frames):0u);
                pb_print("GP0 LAST:%u.%u MS EST  SHARE:%u%%\n",
                    xbox_timing_perf.draw_last_tenths_ms/10u,
                    xbox_timing_perf.draw_last_tenths_ms%10u,
                    xbox_timing_perf.draw_share_pct);
                pb_print("GPU PACKETS:%u  LAST FRAME:%u  POLYGONS:%u\n",
                    gp.calls,xbox_timing_perf.packets_last,xbox_timing_perf.polygons_last);
                pb_print("GPU TOTAL CYCLES: %08X:%08X\n",
                    (unsigned)(gp.cycles>>32),(unsigned)gp.cycles);
                pb_print("LAST GPU PEAK:%u.%u MS EST\n",
                    xbox_timing_perf.draw_peak_tenths_ms/10u,
                    xbox_timing_perf.draw_peak_tenths_ms%10u);
                pb_print("CAPTURE:%u MS PEAK:%u AVG:%u\n",
                    xbox_timing_perf.capture_last_ms,xbox_timing_perf.capture_peak_ms,
                    xbox_timing_perf.capture_samples?
                    xbox_timing_perf.capture_total_ms/xbox_timing_perf.capture_samples:0u);
                pb_print("DISPLAY COPY:%u MS PEAK:%u AVG:%u\n",
                    xbox_timing_perf.blit_last_ms,xbox_timing_perf.blit_peak_ms,
                    xbox_timing_perf.blit_samples?
                    xbox_timing_perf.blit_total_ms/xbox_timing_perf.blit_samples:0u);
                pb_print("FPS = GUEST VBLANKS / REAL TIME, NOT 60 HZ UI\n");
                pb_print("GP0 ~733 MHZ RDTSC EST, NOT NV2A GPU TIME\n");
                pb_print("GUEST SAMPLED ONLY WHEN PARKED OR JOINED\n");
                pb_print("NO GPU BYPASS; STOCK XBOX 64 MiB / FRAME HOLD\n");
                pb_print("\nX: OPTIMISATION PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 39) {
                pb_print("PAGE 39/40: EDGE STEPPING RASTERISER\n\n");
                pb_print("BACKEND: SIGNED-64 INCREMENTAL EDGES\n");
                pb_print("GPU PIXEL OUTPUT: EXACT MATCH TO XBOX_timing TESTS\n");
                pb_print("F3/G3/G4/F4 + TEXTURED GT3/GT4\n");
                pb_print("SAME BARYCENTRIC COLOUR/UV DIVISIONS\n");
                pb_print("GUEST FPS:%u.%02u  LAST FRAME:%u MS\n",
                    xbox_timing_perf.fps_x100/100u,xbox_timing_perf.fps_x100%100u,
                    xbox_timing_perf.work_last_ms);
                pb_print("GP0 CPU:%u.%u MS  SHARE:%u%%\n",
                    xbox_timing_perf.draw_last_tenths_ms/10u,
                    xbox_timing_perf.draw_last_tenths_ms%10u,
                    xbox_timing_perf.draw_share_pct);
                pb_print("PACKETS:%u  ACCEPTED:%u  VRAM PIXELS:%u\n",
                    xbox_timing_gpu_profile_snapshot().calls,
                    xbox_write_gpu_snapshot().accepted,xbox_write_gpu_snapshot().pixels);
                pb_print("GUARDS: STOCK 64 MiB, 900 VBLANK, GPU/IMPORT\n");
                pb_print("COMPARE FPS AND GP0 COST WITH XBOX_timing\n");
                pb_print("NV2A STILL UNUSED FOR POLYGON DRAWING\n");
                pb_print("\nX: BOOT PAGE START+BACK: REBOOT\n");
            } else if (xbox_debug_detail_page == 40) {
                static const char *labels[7]={"F3 20", "G3 30", "G4 38", "GT4 3C", "GT3 34", "ALPHA F4 2A", "OTHER"};
                uint32_t k;
                pb_print("PAGE 40/40: GP0 CPU TIME BY FORMAT\n\n");
                pb_print("XBOX_gpu RASTERIZER, UNCHANGED PIXEL OUTPUT\n");
                pb_print("TSC: 733 MHZ CPU ESTIMATE, NOT NV2A TIME\n");
                for(k=0u;k<7u;k++){
                    Xbox_imports_OpProfile p=xbox_imports_profile_get(k);
                    pb_print("%s: %u CALLS  %u%% GP0 CPU\n",labels[k],p.calls,xbox_imports_profile_pct(k));
                    pb_print("  AVG:%u US  FAIL:%u\n",xbox_imports_profile_avg_us(k),p.failures);
                }
                pb_print("TOTAL:%u CALLS  %u MS GP0 EST  FAIL:%u\n",
                    xbox_imports_profile_calls(),xbox_imports_profile_total_ms(),
                    xbox_imports_profile_total_failures());
                pb_print("GPU/PS1 VRAM COHERENCE REQUIRED FOR NV2A\n");
                pb_print("NO GPU COMMAND BYPASS OR NEW RAM ALIASES\n");
                pb_print("\nX: BOOT PAGE START+BACK: REBOOT\n");
            }
            pb_print("PAGE %02u/40\n", (unsigned)xbox_debug_detail_page);
            pb_draw_text_screen(); while (pb_finished()) {}
            continue;
        }
        pb_print("PAGE 00/40: X_imports COOPERATIVE BOOT\n");
        pb_print("STOCK CRYSTAL XBOX 1.6 / 64 MiB\n\n");
        if (xbox_guest_report()->step == 0) {
        pb_print("REAL GAME DATA + GENERATED CODE LINKED\n");
        pb_print("PS1 RETAIL RAM: 2 MiB (ALLOCATED)\n");
        pb_print("NATIVE PRIMS: 1 MiB SEPARATE (XBOX_primitive)\n");
        pb_print("KUSEG / KSEG0 / KSEG1: TRANSLATED\n");
        pb_print("PS1 SCRATCHPAD: 1 KiB\n\n");
        pb_print("MAIN IMAGE: %s\n", main_report.ok ? "LOADED + VERIFIED" : "ERROR: OUT OF RANGE");
        pb_print("  DATA RANGES: %u    BYTES: %u\n", main_report.ranges, main_report.bytes);
        pb_print("  RAM ADDRESSES: %08X .. %08X\n", main_report.first_addr, main_report.last_addr);
        pb_print("  FNV1A: %08X\n\n", main_report.checksum);
        pb_print("OVERLAYS INCLUDED: %d\n", g_data_overlay_count);
        if (ov) {
            pb_print("SELECTED: %d  WAD SLOT: %d\n", selected, ov->wad_slot);
            pb_print("%s\n", ov->name ? ov->name : "(unnamed)");
            pb_print("OVERLAY RANGES: %d\n", ov->nranges);
            if (loaded_overlay == selected)
                pb_print("LOADED: %s (%u bytes)\n", selected_report.ok ? "YES" : "ERROR", selected_report.bytes);
            else pb_print("LOAD STATE: NOT LOADED / ANOTHER OVERLAY\n");
        }
        pb_print("\nDPAD L/R: CHOOSE OVERLAY  A: LOAD DATA\n");
        pb_print("B: CLEAR RAM + RESTORE MAIN IMAGE\n");
        pb_print("START+BACK (1.5S): DASHBOARD\n\n");
        } else { pb_print("START+BACK: DASHBOARD\n"); }
        { const Xbox_guest_Report *r = xbox_guest_report();
          pb_print("\nX: INIT   Y: ADVANCE GAME BOOT\n");
          pb_print("STAGE: %d   TRAP: %d   TABLE: %u\n",
                   r->step, r->trap, r->table_entries);
          pb_print("GAME EXPORT: 0x%08X\n", r->export_addr);
          pb_print("IMPORT: %s\n", r->import_called ? r->import_called : "none");
          pb_print("FILE OP: %s  RESULT: %d  OPENS: %u\n", xbox_file_last_operation(), xbox_file_last_status(), xbox_file_open_count());
          pb_print("FILE PATH: %.58s\n", xbox_file_last_path());
          pb_print("FILE MODE: %s  READ: %u BYTES\n", xbox_file_last_mode(), xbox_file_read_bytes());
          pb_print("LOGS: %u  LAST LEVEL: %u  BAD PTR: %d\n",
                   xbox_logging_log_count(), xbox_logging_log_level(), xbox_logging_log_invalid());
          if (xbox_logging_log_count()) {
              pb_print("FIRST LOG: %.58s\n", xbox_logging_first_log());
              pb_print("LAST  LOG: %.58s\n", xbox_logging_last_log());
          }
          pb_print("MAIN DATA: %u BYTES  EXIT: %d\n", xbox_boot_main_data_bytes(), xbox_boot_exit_code());
          pb_print("STAGES: 3=EXPORT 4=RELOCS 5=CTORS 6=DATA\n");
          pb_print("TRAPS: -6/-7=STARTUP  -9=GAME IMPORT\n");
        }
        pb_print("Y: PREP, THEN COOPERATIVE GAME WORKER\n");
        if (xbox_coop_scheduler.start_errors)
            pb_print("THREAD START FAILED:%u (SDL THREAD/SEMAPHORE)\n",
                xbox_coop_scheduler.start_errors);
        pb_print("PAGE 00/40\n");
        pb_draw_text_screen(); while (pb_finished()) {}
    }
}

