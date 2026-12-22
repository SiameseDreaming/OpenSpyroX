#include "platform_line.h"
#include "platform_f3.h"
#include "platform_fault.h"
#include "platform_ft4.h"
/* Read worker state only after a cooperative park or final join. */
#include "platform_exit.h"
static unsigned status_saved_audio,trace_saved_audio;
static void x_sample_status(void){
    status_saved_audio=0;
    Xbox_write_GpuStats gpu=xbox_write_gpu_snapshot();
    X_capture_CaptureStatus cs=xbox_capture_capture_status();
    const Xbox_guest_Report *r=xbox_guest_report();
    (void)nxMountDrive('E',"\\Device\\Harddisk0\\Partition1\\");
    FILE *f=fopen(x_backend_burst.title?"E:\\OpenSpyro_TITLE_STOP.txt":x_live_point?"E:\\OpenSpyro_STOP.txt":"E:\\OpenSpyro_ORIGINAL_STOP.txt","wb");
    if(!f)return;
    lab_save();save_route(f);save_tour(f);
    fprintf(f,"dialogue_sprite_passes=%u matched=%u rejected=%u\n",passes_timing,matched_timing,rejected_timing);
    fprintf(f,"lab=%u samples=%u saved=%u error=%u model_faces=%u balloon_submissions=%u\n",
        lab_mode,lab_count,lab_saved,lab_error,faces,dialogue_live.submissions);
    fprintf(f,"extra_projections=%u ring_corners=%u fill_calls=%u\n",
        precision_live.extra_sync,precision_live.fit_sync,precision_live.fill_sync);
    fprintf(f,"graphics_mask=%u fire_corners=%u sparx_corners=%u shadow_triangles=%u\n",graphics_precision,precision_live.lighting.lit[0],precision_live.lighting.lit[1],precision_live.lighting.shadows);
    fprintf(f,"portal_plane_corners=%u\n",precision_live.planes_precision);
    fprintf(f,"shared_depth=%u rejected_depth=%u\n",precision_live.shared_precision,precision_live.conflict_precision);
    extern unsigned retained_frame,portal_moved_frame,uv_moved_frame;
    fprintf(f,"portal_packets=%u portal_moved=%u portal_overflow=%u retained_side=%u mid_uv_corners=%u recovered_quad_depth=%u\n",
        precision_live.portal_packets,portal_moved_frame,precision_live.portal_full,retained_frame,uv_moved_frame,precision_live.recovered_frame);
    const MotionStats_motion *motion=&motion_stats_motion;
    fprintf(f,"motion_enabled=%u hz60=%u pairs=%u built=%u midpoints=%u endpoints=%u busy=%u late=%u lost=%u cuts=%u capacity=%u endpoint_us=%u\n",
        enabled_motion,align_live,motion->pairs,motion->built,motion->midpoints,motion->ends,
        motion->busy,motion->late,motion->lost,motion->cuts,motion->overflow,motion->work_us);
    fprintf(f,"motion_no_hold=%u completed=%u rescue_intro=%u wide_actor=%u camera_actor=%u vertical_edge=%u\n",
        motion->no_hold,motion->completed_no_hold,motion->early_dragon,motion->wide_actor,motion->rot_actor,motion->edge);
    fprintf(f,"motion_pages=%u options=%u quit=%u cheats=%u inventory=%u glyph_overflow=%u flat_sky=%u toggles=%u\n",
        motion->pages[0],motion->pages[1],motion->pages[2],motion->pages[3],motion->pages[4],
        precision_live.motion.sprites.overflow,motion->sky_flat,motion->toggles);
    fprintf(f,"motion_early=%u recovered=%u expired=%u menu=%u menu_ends=%u rescue=%u rescue_ends=%u sprite_corners=%u cache_hits=%u\n",
        motion->early,motion->recovered,motion->expired,motion->menu,motion->menu_ends,
        motion->rescue,motion->rescue_ends,motion->moved[6],motion->cache_hits);
    const Effects_native *effects=&precision_live.motion.effects;
    fprintf(f,"motion_effects=%u moving=%u swirl=%u saturated=%u\n",
        effects->matched,effects->moving,effects->bands,effects->saturated);
    fprintf(f,"motion_overlap=%u overlap_us=%u reserved=%u reserve_us=%u busy_retries=%u\n",
        motion->overlap,motion->overlap_us,motion->prewait,motion->prewait_us,motion->retries);
    for(unsigned i=0;i<24;i++){
        const __typeof__(motion->by[0]) *d=motion->by+i;
        if(d->captures)fprintf(f,"motion_route=%u sub=%d captures=%u eligible=%u pairs=%u still=%u invalid=%u split=%u ready=%u cadence=%u busy=%u mids=%u ends=%u\n",
            i<16?i:8,i<16?-1:(int)i-16,d->captures,d->eligible,d->pairs,d->still,d->invalid,d->split,d->ready,d->cadence,d->gpu,d->mid,d->end);
    }
    const Objects_pacing *o=precision_live.motion.objects;
    fprintf(f,"front_wait=%u front_drop=%u same_actor=%u ambiguous=%u\n",
        motion->front_wait,motion->front_drop,o[0].shared+o[1].shared,o[0].conflicts+o[1].conflicts);
    for(unsigned s=0;s<16;s++)if(route_pacing(s))
        fprintf(f,"scene_motion=%u mids=%u ends=%u\n",s,motion->submitted[s],motion->completed[s]);
    fprintf(f,"motion_objects=%u primary_skips=%u secondary_pairs=%u secondary_skips=%u\n",
        o[0].matched,o[0].rejected,o[1].matched,o[1].rejected);
    fprintf(f,"motion_gems=%u gem_pairs=%u gem_moving=%u other_pairs=%u\n",
        o[0].gem_candidates+o[1].gem_candidates,o[0].gem_pairs+o[1].gem_pairs,
        o[0].gem_moving+o[1].gem_moving,o[0].matched+o[1].matched-o[0].gem_pairs-o[1].gem_pairs);
    fprintf(f,"motion_budget=%u cadence=%u gpu_busy=%u\n",
        motion->budget,motion->cadence,motion->gpu);
    fprintf(f,"motion_terrain=%u primary=%u secondary=%u player=%u sky=%u\n",
        motion->moved[1],motion->moved[2],motion->moved[3],motion->moved[4],motion->moved[5]);
#ifdef X_live_ATLAS_COST
    for(unsigned i=0;i<slow_count_live;i++){
        const SlowAtlas_live *a=slow_atlas_live+i;
        fprintf(f,"atlas_frame=%u discovery_us=%u placement_us=%u refresh_us=%u mode=%u texels=%u patches=%u reused=%u\n",
                a->frame,a->find,a->place,a->refresh,a->mode,a->texels,a->patches,a->reused);
    }
#endif
    for(unsigned i=0;i<4;++i){
        const MotorLog_view *m=&motor_view.log[i];
        fprintf(f,"rumble_phase=%u samples=%u active=%u starts=%u accepted=%u errors=%u missing=%u peak_low=%u\n",
            i,m->samples,m->active,m->starts,m->accepted,m->errors,m->missing,m->peak);
    }
    fprintf(f,"two_ticks=%u\n",two_ticks_view);
    extern unsigned run_stats_live[3];
    fprintf(f,"direct_runs=%u textured=%u opaque=%u accepted_total=%u\n",
            run_stats_live[0],run_stats_live[1],run_stats_live[2],gpu.accepted);
    fprintf(f,"lean_guest=1 hotspot_period=32 visibility_survey=0 legacy_vertex_counts=0 tile_tracking=1\n");
    fprintf(f,"light_profile_frames=%u\n",debug_live.light_frames);
    fprintf(f,"independent_uploads=%u saved_uploads=%u saved_commands=%u saved_discards=%u saved_replays=%u live_prefix=%u\n",
        x_live.independent,x_live.saved_uploads,x_live.saved_commands,x_live.saved_discards,x_live.saved_replays,x_live.prefix);
    fprintf(f,"pause_snapshots=%u cross_resumes=%u wide_snapshots=%u\n",x_live.pause_snapshots,title_pad.resume_count,wide_snapshots_live);
    if(x_backend_burst.title){
        fprintf(f,"manual=%u widescreen=%u requested=%u toggles=%u preference_error=%u\n",!actions_enabled_live,active_wide_live,requested_live,toggles_live,save_error_live);
        extern unsigned stream_stats_live[9];
        const unsigned *s_live=stream_stats_live;
        fprintf(f,"xa_direct=%u raw_reads_avoided=%u bank_reuse=%u bank_jumps=%u gap_fallback=%u stream_fallback=%u\n",
                s_live[0],s_live[1],s_live[2],s_live[3],s_live[4],s_live[5]);
        fprintf(f,"bank_read_us=%u bank_peak_us=%u bank_ge16ms=%u\n",s_live[6],s_live[7],s_live[8]);
        extern unsigned prefetch_stats_live[6];
        const unsigned *pf_live=prefetch_stats_live;
        fprintf(f,"pcm_queued=%u used=%u discarded=%u invalid=%u synchronous=%u no_thread=%u\n",
                pf_live[0],pf_live[1],pf_live[2],pf_live[3],pf_live[4],pf_live[5]);
        extern unsigned rescue_io_live[7];
        fprintf(f,"rescue_pages=%u staged=%u used=%u raw_xa_used=%u pcm_hints=%u busy_polls=%u rejected=%u\n",
                rescue_io_live[0],rescue_io_live[1],rescue_io_live[2],rescue_io_live[3],
                rescue_io_live[4],rescue_io_live[5],rescue_io_live[6]);
        extern unsigned resume_info_live[8];
        const unsigned *rs=resume_info_live;
        fprintf(f,"resume_lba=%u predicted_bank=%u next_bank=%u actual_lba=%u actual_bank=%u history_lba=%u sync_lba=%u sync_bank=%u\n",
                rs[0],rs[1],rs[2],rs[3],rs[4],rs[5],rs[6],rs[7]);
        extern unsigned resume_cost_live[6];
        const unsigned *rc=resume_cost_live;
        fprintf(f,"resume_stage=%u ready_mask=%u cache_copies=%u copy_us=%u bank_waits=%u wait_us=%u\n",
                rc[0],rc[1],rc[2],rc[3],rc[4],rc[5]);
        extern unsigned resume_io_live[4];
        fprintf(f,"resume_pcm_staged=%u consumed=%u invalid=%u demanded_pending=%u\n",
                resume_io_live[0],resume_io_live[1],resume_io_live[2],resume_io_live[3]);
        extern unsigned disk_live[9];
        fprintf(f,"ahead_issued=%u used=%u obsolete=%u invalid=%u no_thread=%u\n",
            disk_live[0],disk_live[1],disk_live[2],disk_live[3],disk_live[4]);
        fprintf(f,"filtered_windows=%u filtered_sectors=%u track_hints=%u track_hits=%u\n",
            disk_live[5],disk_live[6],disk_live[7],disk_live[8]);
        extern unsigned storage_live[6];
        fprintf(f,"pack_physical=%u handle_reuse=%u page_revisits=%u seek_prefetch=%u pcm_restart_hits=%u evictions=%u\n",
                storage_live[0],storage_live[1],storage_live[2],storage_live[3],storage_live[4],storage_live[5]);
        extern unsigned asset_stats_live[9],flame_ready_live;
        fprintf(f,"superflame_asset=%u\n",flame_ready_live);
        const unsigned *a_live=asset_stats_live;
        fprintf(f,"pack_opens=%u pages=%u page_hits=%u packed_sectors=%u pcm_hits=%u history_fallback=%u pack_errors=%u pcm_banks=%u missing_audio=%u\n",
                a_live[0],a_live[1],a_live[2],a_live[3],a_live[4],a_live[5],a_live[6],a_live[7],a_live[8]);

        fprintf(f,"gameplay_late_checks=%u covered_by_draw=%u\n",pace_live.late,pace_live.covered);
        extern unsigned buffered_live,requests_live,hits_live;
        fprintf(f,"buffered_bin_opens=%u sector_reads=%u sector_hits=%u\n",buffered_live,requests_live,hits_live);
        extern unsigned slow_sector_live,slow_other_live,peak_sector_live,peak_other_live;
        fprintf(f,"sector_ge16ms=%u other_ge16ms=%u sector_peak_us=%u other_peak_us=%u\n",
                slow_sector_live,slow_other_live,peak_sector_live,peak_other_live);
        if(!short_live)hot_report_live(f,"E:\\OpenSpyro_HOT.csv");
    }
    play_save_live(f);
    fprintf(f,"vertex_breaks=%u page_checks=%u page_waits=%u page_wait_ms=%u page_timeouts=%u\n",
        x_live_breaks,x_live_reuse,x_live_waits,x_live_wait_ms,x_live_timeouts);
    fprintf(f,"idle_retirements=%u shift_lookups=%u shift_hits=%u\n",retired_wait,lookups_wait,motion_stats_motion.cache_hits);
    fprintf(f,"additive_quads=%u rescue_additive=%u\n",additive_live,rescue_live);
    for(unsigned k=1;k<=3;k++){
        Track_live t=sync_live.track[k];
        fprintf(f,"sync_scene=%u updates=%u ticks=%u played_frames=%u limited=%u anchors=%u\n",k,t.updates,t.ticks,t.played,t.limited,t.resets);
    }
#ifdef X_live_SUBPIXEL
    fprintf(f,"precision_frames=%u terrain_polys=%u terrain_corners=%u resolved_corners=%u changed_corners=%u tagged_polys=%u frozen_corners=%u spill_packets=%u\n",
            precision_live.frames,precision_live.polys,precision_live.corners,precision_live.adjusted,
            precision_live.changed,precision_live.tagged,precision_live.frozen,precision_live.spill);
    for(unsigned i=0;i<3;i++)
        fprintf(f,"model_layer=%u corners=%u resolved=%u changed=%u\n",i+2,precision_live.submitted[i],
            precision_live.resolved[i],precision_live.moved[i]);
    fprintf(f,"pad_guard=%u poll_peak=%u poll_batch_limit=%u\n",xbox_controller_padpoll_guard(),
        xbox_controller_padpoll_peak(),XBOX_controller_PER_VBLANK_MAX);
    fprintf(f,"terrain_uv=%u corrected=%u missing=%u guarded=%u flat=%u\n",
        precision_live.eligible_audio,precision_live.corrected_audio,precision_live.missing_audio,
        precision_live.guard_audio,precision_live.flat_audio);
    fprintf(f,"quick_route=%u precision_failed=%u midpoint_schema=4 probes=%u\n",short_live,actions_enabled_live && !precision_live.changed,probes_probes);
#endif
    fprintf(f,"balloon_frames=%u wall_ms=%u worker_ms=%u slow50=%u peak_ms=%u\n",
        dialogue_live.frames,dialogue_live.ms,dialogue_live.worker,dialogue_live.slow,dialogue_live.peak);
    fprintf(f,"replay_spans=%u grouped=%u advanced=%u stationary=%u moved=%u\n",
        x_live.spans_atlas,x_live.grouped_atlas,x_live.advanced_atlas,x_live.stationary_atlas,x_live.moved_atlas);
    extern unsigned budget_probes,space_probes,repacked_probes;
    fprintf(f,"atlas_budget=%u no_space=%u partial_repack=%u\n",budget_probes,space_probes,repacked_probes);
    extern unsigned dense_wire,kept_wire[3];
    fprintf(f,"dense_atlas=%u keep_three_quarters=%u keep_half=%u keep_quarter=%u\n",dense_wire,kept_wire[0],kept_wire[1],kept_wire[2]);
    fprintf(f,"layout_attempts=%u retained_layouts=%u slots_refilled=%u\n",attempted_live,retained_live,refilled_live);
    write_credits_live(f,&creditsLog_live);
    fprintf(f,"credits_due=%u overlap=%u waits=%u busy=%u covered=%u\n",
            creditsPace_live.elapsed,creditsPace_live.late,creditsPace_live.waits,creditsPace_live.busy,creditsPace_live.covered);
    fprintf(f,"after_hold_game=%u pause=%u rescue=%u\n",gameDue_live,menuPace_live.elapsed,rescuePace_live.elapsed);
    fprintf(f,"flyby_holds=%u hold_elapsed=%u due_after_hold=%u\n",flyHolds_live,flyElapsed_live,flyDue_live);
    fprintf(f,"flyby_elapsed=%u waited=%u busy=%u overlap=%u covered=%u rect_replays=%u\n",
        flyPace_live.elapsed,flyPace_live.waits,flyPace_live.busy,flyPace_live.late,flyPace_live.covered,x_live.rectangles);
    fprintf(f,"opening_elapsed_vbl=%u waited=%u busy=%u\n",intro_live.elapsed,intro_live.waits,intro_live.busy);
    fprintf(f,"split_elapsed=%u split_wait=%u split_busy=%u textured_probe_hits=%u alternate_packs=%u\n",
        splitDue_live,splitWait_live,splitBusy_live,opaque_live,packed_live);
    fprintf(f,"aligned=%u hardware_queries=%u covered_holds=%u elapsed_holds=%u\n",align_live,refresh_live.queries,refresh_live.reused,elapsed_holds_texture);
    for(unsigned i=0;i<4;i++){
        static const char *const scenes[]={"game","pause","dragon","fairy"};
        const DetailUse_live *v=detail_use_live+i;
        if(v->draws)fprintf(f,"detail_scene=%s draws=%u last_depth=%u last_level=%u\n",
                scenes[i],v->draws,v->depth,v->level);
    }
    fprintf(f,"demo_frames=%u wall_ms=%u worst_ms=%u ge50=%u free_pages=%u\n",
            demo_play_live.frames,demo_play_live.ms,demo_play_live.worst,demo_play_live.slow,demo_play_live.free_min);
    fprintf(f,"world_detail=%u preference_error=%u\n",detail_choice_live,detail_save_error_live);
    if(detail_run_live)fprintf(f,"detail_run=%u samples=%u complete=%u error=%u saved=%u\n",
        detail_run_live,detail_count_live,detail_count_live==DETAIL_KEYS_live,tour_live.error,detail_saved_live);
    if(actions_enabled_live && detail_run_live!=2)fprintf(f,"actions=%u phase=%u complete=%u error=%u saved=%u intervals=%u clock_saved=%u run=%u jump=%u landing=%u charge=%u flame=%u hit=%u defeated=%u rescue=%u dialogue=%u flash=%u returned=%u\n",
        act_live.frames,act_live.phase,act_live.done,act_live.error,act_live.saved,interval_count_live,interval_saved_live,
        act_live.ran,act_live.jumped,act_live.landed,act_live.charged,act_live.flame,act_live.hit,act_live.defeated,
        act_live.rescued,act_live.dialogue,act_live.flash,act_live.returned);
    if(tour_enabled_live && !short_live)fprintf(f,"visual=%u pairs=%u\n",visual_saved_live,PAIRS_live);
    if(tour_enabled_live && detail_run_live!=2)fprintf(f,"tour_ready=%u page=%u samples=%u wall_ms=%u complete=%u error=%u saved=%u\n",
        tour_data_live.ready,(extra_live()?TOUR_PAGES_live:tour_live.index+1),tour_live.samples,tour_live.wall,tour_live.samples==tour_goal_live(),tour_live.error,tour_live.saved);
    fprintf(f,"boot_level=%u\n",boot_level_live);
    fprintf(f,"level_requests=%u last_target=%u\n",picker_live.requests,picker_live.last);
    write_costs_live(f);
    fprintf(f,"colored_envs=%u last_clear_rgb=%06X\n",x_live_colored,x_live_bg_rgb);
    fprintf(f,"atlas_height_limit=%u atlas_patch_limit=%u\n",X_live_HEIGHT,X_gpu_MAX_PATCHES);
    fprintf(f,"atlas_split_frames=%u atlas_submissions=%u\n",x_live_splits,x_live_groups);
    fprintf(f,"frames=%u target=%u state=%u stop=%u csv_status=%u\n",
        x_backend_burst.title?title_count:x_backend_burst.count,x_backend_burst.title?0:x_backend_burst.limit,x_backend_burst.state,x_burst_stop_reason,x_backend_csv_status);
    if(x_backend_burst.title){
        fprintf(f,"history=%u elapsed_vbl=%u waited=%u busy=%u\n",X_live_HISTORY,pace_live.elapsed,pace_live.waits,pace_live.busy);
        for(unsigned j=0;j<4;j++)
            fprintf(f,"quad_abr=%u queued=%u replayed=%u\n",j,x_live.quads[j],x_live.quad_replays[j]);
        for(unsigned j=0;j<256;j++){
            for(unsigned wide=0;wide<2;wide++){
                const Session_live *m=&session_levels_live[wide][j];
                if(m->frames)fprintf(f,"play_mode=%u level=%u frames=%u wall_ms=%u worst_ms=%u ge50=%u min_free_pages=%u\n",
                    wide,j,m->frames,m->ms,m->worst,m->slow,m->free_min);
            }
            const X_live_Level *l=&level_live[j];
            if(l->frames)fprintf(f,"cost_level=%u sky_us=%u atlas_us=%u packets=%u world_us=%u otag_us=%u\n",
                                 j,l->sky_us,l->atlas_us,l->packets,l->world_us,l->otag_us);
            if(l->frames)fprintf(f,"level=%u frames=%u wall_ms=%u replay_tenths=%u over_50ms=%u min_free_pages=%u\n",
                j,l->frames,l->ms,l->replay,l->slow,l->free_min);
        }
    }
    fprintf(f,"start_yield=%u last_yield=%u waited_vblanks=%u limit=%u guard=%u\n",
        x_backend_burst.start_yield,x_backend_burst.last_yield,xbox_sync_vsync_waited_vblanks(),
        XBOX_sync_MAX_WAITED_VBLANKS,xbox_sync_vsync_guard_reason());
    fprintf(f,"accepted=%u ceiling=%u batch_pending=%u peak=%u batch_limit=%u\n",
        gpu.accepted,x_sample_packet_limit(),xbox_queue_batch_pending(),xbox_queue_batch_peak(),XBOX_queue_BATCH_MAX);
    fprintf(f,"last_opcode=0x%02X last_error=%u guest_addr=0x%08X failures=%u\n",
        gpu.last_opcode,gpu.last_error,gpu.last_guest_addr,gpu.failures);
    /* At a TITLE park these records were consumed and deliberately retained
     * until export. A joined worker may have genuinely unconsumed records. */
    fprintf(f,x_backend_burst.title && xbox_coop_scheduler.paused?
        "retained_capture=%u drops=%u bad_ptr=%u handoff_errors=%u joined=%u\n":"pending_capture=%u drops=%u bad_ptr=%u handoff_errors=%u joined=%u\n",
        cs.count,cs.dropped,cs.bad_pointer,xbox_coop_scheduler.handoff_errors,(unsigned)xbox_coop_scheduler.joined);
    fprintf(f,"empty_total=%u empty_peak=%u empty_limit=%u empty_total_ms=%u trailing_empty=%u trailing_ms=%u\n",
        x_backend_burst.empty_total,x_backend_burst.empty_peak,X_frame_EMPTY_LIMIT,x_backend_burst.empty_total_ms,
        x_backend_burst.empty_streak,x_backend_burst.empty_ms);
    fprintf(f,"held_total=%u trailing_held=%u trailing_hold_cycles=%u\n",
        x_live_hold_total,x_live_held,x_live_wait_cycles);
    fprintf(f,"point_filter=%u queue_limit=%u\n",(uint32_t)x_live_point,x_backend_burst.title?X_live_TITLE_CAP:X_live_CAP);
    fprintf(f,"queued=%u discarded=%u replayed=%u pending=%u peak_draws=%u unsafe=%u capacity=%u partial=%u transfers=%u reads=%u\n",
        x_live.queued,x_live.discarded,x_live.replayed,x_live.pending,x_live.peak,x_live.unsafe,
        x_live.capacity,x_live.partial,x_live.transfers,x_live.reads);
    if(x_backend_burst.title)fprintf(f,"fade_queued=%u fade_discarded=%u fade_replayed=%u replay_ms=%u vsync_calls=%u\n",
        x_live.fades,x_live.fade_discard,x_live.fade_replay,(unsigned)(x_live.replay_cycles/X_wrapped_CYCLES_PER_MS),
        xbox_sync_vsync_calls());
    if(x_backend_burst.title)fprintf(f,"pad_polls=%u start_reports=%u start_edges=%u connected=%u\n",
        title_pad.reports,title_pad.start_reports,title_pad.edges,title_pad.connected);
    if(x_backend_burst.title)fprintf(f,"save_labels=%u title_labels=%u create_calls=%u tag_reads=%u write_calls=%u verify_reads=%u\n",
        save_menu_live,storage_labels_live,creates_live,tag_reads_live,writes_live,reads_live);
    if(x_backend_burst.title && save_enabled_live)
        fprintf(f,"cards=udata generation=%u commits=%u recovered=%u blocked=%u errors=%u icon_error=%u\n",
                saved_game_live.sequence,commits_live,recovered_live,blocked_live,errors_live,icon_error_live);
    else if(x_backend_burst.title)fprintf(f,"cards=absent port0=%u port1=%u invalid_ports=%u\n",
        card_probe.calls[0],card_probe.calls[1],card_probe.invalid);
    fprintf(f,"boot_rows=%u boot_status=%u logo_uploads=%u record_limit=%u vertex_limit=%u\n",
        boot_count,boot_status,boot_upload,X_capture_MAX_RECORDS,X_capture_MAX_VERTICES);
    fprintf(f,"auto_launch=%u auto_park=%u f4_accepted=%u\n",
        x_live_auto_launch,x_live_auto_park,x_live_f4_count());
    fprintf(f,"gt3_semi_abr0=%u abr1=%u abr2=%u abr3=%u\n",x_live_semi[0],x_live_semi[1],x_live_semi[2],x_live_semi[3]);
    x_live_peak_check();
    fprintf(f,"line50=%u lines_queued=%u lines_replayed=%u input_carries=%u\n",x_live.lines50,x_live.lines_queued,x_live.lines_replayed,x_live_swap.carries);
    fprintf(f,"line40=%u capture_limit=%u peak_packets=%u peak_flushes=%u peak_clears=%u last_clear_at=%u peak_vblanks=%u peak_spill_bytes=%u\n",
        x_live_lines,X_live_LIMIT,x_live_peak.packets,x_live_peak.flushes,x_live_peak.clears,x_live_peak.last_clear,x_live_peak.vblanks,x_live_peak.bytes);
    fprintf(f,"display_parks=%u nonempty_origins=%u unflushed=%u unpaced=%u invalid_origins=%u row_limit=%u\n",
        x_live_swap.display_parks,x_live_swap.nonempty,x_live_swap.unflushed,x_live_swap.unpaced,x_live_swap.invalid,X_live_ROW_LIMIT);
    fprintf(f,"f3_semi_abr0=%u abr1=%u abr2=%u abr3=%u\n",x_live_f3[0],x_live_f3[1],x_live_f3[2],x_live_f3[3]);
    fprintf(f,"g4_semi_abr0=%u abr1=%u abr2=%u abr3=%u\n",x_live_g4[0],x_live_g4[1],x_live_g4[2],x_live_g4[3]);
    fprintf(f,"g3_semi_abr0=%u abr1=%u abr2=%u abr3=%u\n",x_live_g3[0],x_live_g3[1],x_live_g3[2],x_live_g3[3]);
    fprintf(f,"ft3_semi_accepted=%u\n",x_live_ft3);
    extern uint32_t x_live_ft4_semi,x_live_gt4_semi;
    fprintf(f,"gt4_semi=%u\n",x_live_gt4_semi);
    fprintf(f,"pad_updates=%u ft4_semi=%u buttons=%u\n",x_live_swap.pad_updates,x_live_ft4_semi,title_pad.buttons);
    fprintf(f,"ft4_accepted=%u\n",xbox_quad_ft4_count());
    if(xbox_coop_scheduler.joined)
        fprintf(f,"trap=%u import=%s\n",(unsigned)r->trap,r->import_called?r->import_called:"none");
    if(x_backend_burst.title && xbox_coop_scheduler.paused && (x_burst_stop_reason==1 || x_burst_stop_reason==2)){
        Xbox_gpu_GpuStats g=xbox_gpu_gpu_stats();
        fprintf(f,"failure=%s failure_yield=%u render_failed=%u capture_ok=%u records=%u decoded=%u ready=%u\n",
            x_live_cause(g,x_live_render_failed),xbox_coop_safe_yield_count,x_live_render_failed,
            (unsigned)x_capture_capture_ok,cs.count,g.packets,g.ready);
        fprintf(f,"vertices=%u vertex_limit=%u alloc_fail=%u overflow=%u invalid=%u unsupported=%u alpha_skipped=%u\n",
            g.vertices,X_capture_MAX_VERTICES,g.alloc_fail,g.overflow,g.invalid,g.unsupported,g.alpha_skipped);
        fprintf(f,"atlas_height=%u atlas_limit=%u patches=%u patch_limit=%u textured=%u mapped=%u missing=%u windows=%u\n",
            g.atlas_height,X_live_HEIGHT,g.patches,X_gpu_MAX_PATCHES,g.textured_packets,g.valid_textured,
            g.missing_textures,g.texture_window_packets);
        int complete=x_live_dump(f,cs.count);
        fprintf(f,"packet_dump_complete=%u\n",(unsigned)complete);
    }
    int status_ok=!ferror(f);
    status_saved_audio=fclose(f)==0 && status_ok;
}
static void x_sample_save(void){
    if(!diagnostics_session){
        stop_view();
        if(x_backend_burst.limit==X_sample_CAP){x_live_finish();x_sample_select_budget(0);}
        x_backend_csv_status=1;
        return;
    }
    if(sweep_launch){if(!tourResult_launch)save_tour(NULL);x_backend_csv_status=saved_tour?1:3;return;}
    stop_view();
    x_live_note("save_begin",x_burst_stop_reason,x_backend_csv_status);
    if(x_backend_burst.title && (xbox_coop_scheduler.paused || xbox_coop_scheduler.joined))report_live();
    boot_save();
    if(boot_status)x_live_note("boot_closed",boot_count,boot_status);
    if(x_backend_burst.limit==X_sample_CAP){x_live_note("drain",x_live.pending,0);x_live_finish();}
    if(x_backend_burst.title){
        if(!short_live){title_save();bench_save_live();}
        tour_save_live();
        save_mid_stats();
        if(!short_live){detail_save_live();visual_save_live();}
        if((!benchmarkRoute.selected || suite_tour.stage) && detail_run_live!=2){action_save_live();intervals_save_live();}
        if(short_live)x_backend_csv_status=tour_live.saved && act_live.saved && mid_saved_stats && interval_saved_live?1:3;
    }else x_backend_save_results();
    x_live_note("csv_closed",x_burst_stop_reason,x_backend_csv_status);
    if(x_backend_burst.limit==X_sample_CAP){x_sample_status(); x_sample_select_budget(0);}
    unsigned before=trace_lines;
    x_live_note("save_end",x_burst_stop_reason,x_backend_csv_status);
    trace_saved_audio=trace_lines==before+1 && !trace_errors;
}

/* Called after x_sample_save has closed the final trace and the worker is
 * safely parked. No synthetic pad events or reboot on a partial test. */
static int export_ready_audio(void){
    if(suite_tour.stage && (suite_tour.error || n_tour!=N_tour || !saved_tour || !suite_tour.lab_done ||
       !lab_saved || !act_live.done || !act_live.saved || !interval_saved_live ||
       interval_count_live!=act_live.frames || !benchmarkRoute.selected))return 0;
    if(benchmarkRoute.selected && (!benchmarkRoute.done || benchmarkRoute.error || !saved_route || recorded_route!=CAP_route))return 0;
    return dashboard_audio((Export_audio){
        .stopped=x_backend_burst.title && x_burst_stop_reason==4 && title_count,
        .parked=xbox_coop_scheduler.paused,
        .clean=!xbox_coop_scheduler.handoff_errors && !x_live_render_failed &&
            !x_burst_capture_bad && !x_burst_capture_drops && !blocked_live && !errors_live &&
            !icon_error_live && !save_error_live && !detail_save_error_live &&
            !act_live.error && !tour_live.error && !audio_live.device_error && !x_live_cd_error,
        .boot=boot_status==1,.audio=x_live_exported,.csv=x_backend_csv_status==1,
        .stop_file=status_saved_audio,.trace=trace_saved_audio,
        .actions=actions_enabled_live && !benchmarkRoute.selected,.tour=tour_enabled_live,.quick=short_live,.detail=detail_run_live,
        .hot=hot_saved_audio,.debug=!debug_live.runs || bench_saved_audio,
        .flight_ok=tour_live.done && tour_live.samples==tour_goal_live() && tour_live.saved,
        .mid_ok=mid_saved_stats && mid_complete_audio,
        .visual_ok=visual_saved_live,
        .detail_ok=tour_live.done && detail_count_live==DETAIL_KEYS_live && detail_saved_live,
        .actions_ok=act_live.done && act_live.saved && interval_saved_live &&
                    interval_count_live==tour_live.samples+act_live.frames
    });
}
