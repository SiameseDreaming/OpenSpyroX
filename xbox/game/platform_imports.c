#include "platform_trial.h"
#include "platform_trace.h"
#include "../limits_limits.h"
#include "../timing_gpu_profile.c"
#include "platform_profiler.c"
#include "../imports_profile.c"
#include "platform_capture.c"
#include "../backend_skip.c"
#include "vsync_vsync_trace.h"
/* Type-correct import ABI from open-spyro/src/native/host/imports.c.
   Only context accessors are functional; gameplay, GPU, IO and pads imports
   deliberately fail closed through wasm2c's trap system. */
#include "guest_module.h"
#include "wasm-rt.h"

volatile const char *xbox_guest_last_import = "none";

static void unavailable(const char *name) {
    xbox_guest_last_import = name;
    wasm_rt_trap(WASM_RT_TRAP_UNREACHABLE);
}

wasm_rt_memory_t *w2c_env_memory(struct w2c_env *e) { return &e->memory; }
wasm_rt_funcref_table_t *w2c_env_0x5F_indirect_function_table(struct w2c_env *e) { return &e->table; }
u32 *w2c_env_0x5F_memory_base(struct w2c_env *e) { return &e->memory_base; }
u32 *w2c_env_0x5F_table_base(struct w2c_env *e) { return &e->table_base; }
u32 *w2c_env_0x5F_stack_pointer(struct w2c_env *e) { return &e->stack_pointer; }

#define ENV_VOID0(name) void w2c_env_##name(struct w2c_env *e) { (void)e; unavailable(#name); }
#define ENV_VOID1(name) void w2c_env_##name(struct w2c_env *e,u32 a) { (void)e;(void)a; unavailable(#name); }
#define ENV_VOID2(name) void w2c_env_##name(struct w2c_env *e,u32 a,u32 b) { (void)e;(void)a;(void)b; unavailable(#name); }
#define ENV_VOID3(name) void w2c_env_##name(struct w2c_env *e,u32 a,u32 b,u32 c) { (void)e;(void)a;(void)b;(void)c; unavailable(#name); }
#define ENV_VOID4(name) void w2c_env_##name(struct w2c_env *e,u32 a,u32 b,u32 c,u32 d) { (void)e;(void)a;(void)b;(void)c;(void)d; unavailable(#name); }
#define ENV_U32_0(name) u32 w2c_env_##name(struct w2c_env *e) { (void)e; unavailable(#name); return 0; }
#define ENV_U32_1(name) u32 w2c_env_##name(struct w2c_env *e,u32 a) { (void)e;(void)a; unavailable(#name); return 0; }
#define ENV_U32_2(name) u32 w2c_env_##name(struct w2c_env *e,u32 a,u32 b) { (void)e;(void)a;(void)b; unavailable(#name); return 0; }
/* Xbox_display captured PS1 display configuration: ENV_VOID0(Draw_Reset) */
/* Xbox_display captured PS1 display configuration: ENV_VOID1(Draw_DisplayEnable) */
/* Xbox_display captured PS1 display configuration: ENV_VOID2(Draw_DisplayArea) */
/* Xbox_display captured PS1 display configuration: ENV_VOID2(Draw_DisplayHorizontalRange) */
/* Xbox_display captured PS1 display configuration: ENV_VOID2(Draw_DisplayVerticalRange) */
/* Xbox_display captured PS1 display configuration: ENV_VOID1(Draw_SetDisplayMode) */
/* Xbox_state now implements Draw_SetTexpageMode in state_gpu_state.c. */
/* Xbox_state now implements Draw_SetTextureWindow in state_gpu_state.c. */
/* Xbox_state now implements Draw_SetAreaStart in state_gpu_state.c. */
/* Xbox_state now implements Draw_SetAreaEnd in state_gpu_state.c. */
/* Xbox_state now implements Draw_SetOffset in state_gpu_state.c. */
/* Xbox_mask: real mask-state tracking replaces Draw_SetMask placeholder */
/* Xbox_vram real PS1 VRAM: ENV_VOID4(Draw_ClearImage) */
/* Xbox_vram real PS1 VRAM: ENV_VOID2(Draw_LoadImage) */
/* Xbox_vram real PS1 VRAM: ENV_VOID2(Draw_StoreImage) */
/* Xbox_vram real PS1 VRAM: ENV_VOID3(Draw_MoveImage) */
/* Xbox_queue empty-command-buffer implementation: ENV_VOID0(Draw_ResetBuffer) */
/* Xbox_queue empty-command-buffer implementation: ENV_VOID0(Draw_FlushBuffer) */
/* Xbox_queue empty-command-buffer implementation: ENV_U32_0(Draw_ExequeSync) */
/* Xbox_queue supports 0x40/0x50/0x20/0x22/0x30/0x32/0x38/0x3A/0x3C/0x3E/0x2C/0x2E/0x34/0x36/0x26 and 0x2A alpha F4 in shared VRAM; other opcodes trap. */
/* Xbox_sync: nontrapping VSync bridge with bounded call budget. */
/* Xbox_input: bounded diagnostic-only Psyz_PadsPoll import. */
/* Xbox_pad MyPadInit(int mode) bridge; no guest pad state yet. */

#define HOST_VOID1(name) void w2c_host_##name(struct w2c_host *h,u32 a) { (void)h;(void)a; unavailable(#name); }
#define HOST_VOID2(name) void w2c_host_##name(struct w2c_host *h,u32 a,u32 b) { (void)h;(void)a;(void)b; unavailable(#name); }
#define HOST_U32_0(name) u32 w2c_host_##name(struct w2c_host *h) { (void)h; unavailable(#name); return 0; }
#define HOST_U32_1(name) u32 w2c_host_##name(struct w2c_host *h,u32 a) { (void)h;(void)a; unavailable(#name); return 0; }
#define HOST_U32_2(name) u32 w2c_host_##name(struct w2c_host *h,u32 a,u32 b) { (void)h;(void)a;(void)b; unavailable(#name); return 0; }
#define HOST_U32_3(name) u32 w2c_host_##name(struct w2c_host *h,u32 a,u32 b,u32 c) { (void)h;(void)a;(void)b;(void)c; unavailable(#name); return 0; }
#define HOST_U32_4(name) u32 w2c_host_##name(struct w2c_host *h,u32 a,u32 b,u32 c,u32 d) { (void)h;(void)a;(void)b;(void)c;(void)d; unavailable(#name); return 0; }
/* Xbox_write provides actual host.write */
/* Xbox_logging supplies real, bounded host.log */
HOST_VOID1(exit)
#include "platform_clock.inc"
/* Xbox_file supplies fopen */
/* Xbox_file supplies fclose */
/* Xbox_file supplies fread */
HOST_U32_3(fwrite)
/* Xbox_file supplies fseek */
/* Xbox_file supplies ftell */
#include "platform_card.h"
CardProbe card_probe;
u32 w2c_host_card_path(struct w2c_host *h,u32 port,u32 buf,u32 len){
    (void)h; (void)buf; (void)len;
    return absent_card(&card_probe,port);
}
/* Xbox_overlay implements bounded host.overlay_image(slot, dst). */

/* Real, bounded Xbox file I/O; remaining imports still trap. */
#include "platform_fileio_wrapped.c"

/* Actual Open-Spyro host.log import, safely reading compact guest RAM. */
#include "debug_logging.c"

/* Console diagnostics for guest stdout/stderr. */
#include "write_write.c"

/* Xbox_mask mask state: monitor only; not a rasterizer. */
#include "mask_mask.c"

/* Xbox_vram: actual 1024x512x16 VRAM operations, not NV2A display. */
#include "platform_vram_wrapped.c"
#include "../write_vram_write.c"
#include "../texture_vram_tex.c"

/* Xbox_write: immediate CPU primitive writes and truthful queue accounting. */
#include "platform_gpu_queue.c"

/* Xbox_display: PS1 display state only; NO video output or GPU primitives. */
#define w2c_env_Draw_DisplayArea x_live_set_origin
#include "display_display.c"
#undef w2c_env_Draw_DisplayArea

/* Xbox_pad: MyPadInit mode request is recorded, not fully emulated. */
#include "pad_pad.c"

/* Xbox_sync: VSync bridge. Unsupported excessive waits trap intentionally. */
#include "platform_title.h"
#include "memory_memory_adapter.h"
TitlePad title_pad;
#include "platform_input.inc"
#include "platform_origin.inc"
#include "platform_vsync.inc"
/* Last real guest count query, observed only at a cooperative park. */
#include "platform_clock.h"
#include "timer.h"
static uint32_t previous_clock;
unsigned fast_stream;
Clock_live refresh_live;
uint32_t published_live,align_live;
uint32_t x_live_query_tick;
__attribute__((noinline))
#include "platform_balloon.h"
u32 w2c_env_Psyz_VideoVSync(struct w2c_env *e, u32 mode) {
    u32 result;
    uint32_t guest_pc=(uint32_t)(uintptr_t)__builtin_return_address(0);
    uint32_t tick_before=xbox_sync_vsync_waited_vblanks();
    (void)e;
    { uint64_t t=xbox_timing_read_tsc();
      xbox_capture_capture_vblank();
      if(title_pad.active)x_live_publish(X_live_SYNC,status79.count,mode);
      xbox_wrapped_profiler_add(X_wrapped_DRAW_STATE,xbox_timing_read_tsc()-t);
    }
    /* Never time the VSync wait itself: it blocks until the UI resumes. */
    x_live_timing(&x_live_swap,mode,status79.count);
    result = xbox_sync_vsync_step(mode);
    if(mode==0 && title_pad.active && align_live)refresh_live.waited=1;
    if((int32_t)mode<0){
        if(title_pad.active && (align_live || fast_stream) && !xbox_sync_vsync_guard_reason()){
            unsigned state=x_live_word(0x800757d8u);
            result=query_clock(&refresh_live,&previous_clock,xbox_sync_vsync_waited_vblanks(),result,published_live,
                (state==0 || state==8 || state==11 || (state==12 && balloon_live(state,0,x_live_word(0x800777e8u)))) &&
                !x_live_word(0x80075714u),fast_stream);
        }
        else if(title_pad.active && !align_live){previous_clock=xbox_sync_vsync_waited_vblanks();refresh_live.ready=0;}
        x_live_query_tick=result;
    }
    xbox_vsync_vsync_record(guest_pc,mode,tick_before,
                        xbox_sync_vsync_waited_vblanks(),xbox_sync_vsync_guard_reason());
    if (xbox_sync_vsync_guard_reason())
        unavailable("Psyz_VideoVSync (budget/unsupported)");
    return result;
}

/* Xbox_controller: bounded poll, with port zero enabled only in TITLE. */
#include "platform_pad.inc"
void w2c_env_Psyz_PadsPoll(struct w2c_env *e) {
    (void)e;
    { uint64_t t=xbox_timing_read_tsc();
      int ok=xbox_controller_padpoll_step(xbox_pad_pad_seen_init(),
                                xbox_pad_pad_connected(),
                                xbox_pad_pad_sdl_buttons(),
                                x_live_poll_epoch(&x_live_swap,xbox_sync_vsync_waited_vblanks()));
      if(ok && title_pad.active){
          if(!e || e->memory_base!=SPYRO_MODULE_BASE)unavailable("TITLE pad memory base");
          title_report(&title_pad,xbox_memory_guest_checked((uint64_t)e->memory_base+TITLE_PORT_OFFSET,4));
      }
      xbox_wrapped_profiler_add(X_wrapped_PAD_POLL,xbox_timing_read_tsc()-t);
      if(!ok)unavailable("Psyz_PadsPoll (bounded VBlank guard)");
    }
}

/* Xbox_overlay: exact upstream host.overlay_image ABI, with validation and budget. */
#include "platform_overlay.c"
u32 w2c_host_overlay_image(struct w2c_host *h, u32 slot, u32 dst) {
    u32 result;
    (void)h;
    { uint64_t t=xbox_timing_read_tsc();
      result = xbox_overlay_overlay_apply(slot, dst);
      xbox_wrapped_profiler_add(X_wrapped_OVERLAY,xbox_timing_read_tsc()-t);
    }
    if (result == 2u) unavailable("overlay_image (budget)");
    return result;
}

/* State-only drawing-register bridge; import ABI preserved. */
/* Keep prior state handlers, rename only the texpage handler:
 * the pointer addresses the segmented wasm guest stack, not env.memory.data. */
#define w2c_env_Draw_SetTexpageMode xbox_packet_previous_texpage_mode
#include "../state_gpu_state.c"
#undef w2c_env_Draw_SetTexpageMode
#include "../bridge_bridge.c"
#define X_live_LINE_BEGIN() x_live_publish(X_live_LINE,status79.count,opcode)
#include "platform_packet.inc"
#define X_live_WIRE(a,n) (light_live?ot_wire_live(a,n):NULL)
#define X_live_PACKET(a,n,p,len) x_live_packet(a,n,p,len)
#include "platform_gpu_backend.c"
#undef X_live_WIRE
#undef X_live_PACKET
void w2c_env_Draw_SetTexpageMode(struct w2c_env *e,u32 ptr) {
    u32 mode=0;
    int valid=e && xbox_bridge_read_guest_texmode(ptr,&mode);
    xbox_packet_texmode_observe(ptr,mode,valid);
    if (!valid) unavailable("Draw_SetTexpageMode (bad wasm pointer)");
    { uint64_t t=xbox_timing_read_tsc();
      xbox_packet_previous_texpage_mode(e,mode);
      xbox_submit_draw_mode_word(mode); /* only GP0 E1 sets ABR; E4 is ignored */
      xbox_wrapped_profiler_add(X_wrapped_DRAW_STATE,xbox_timing_read_tsc()-t);
    }
}
#include "platform_run.inc"
u32 draw_bound_live(struct w2c_env *e,u32 addr,u32 max_len,const uint8_t *mapped) {
    extern volatile uint32_t x_gte_profile;
    const int timing=!light_live || x_gte_profile;
    u32 consumed;
    uint32_t temporary[12],*wire=capture_wire_live(temporary);
    u32 error;
    /* The validator snapshots the draw state once and rejects either mask.
     * Only successful packets reach capture. Preserve the pre-draw ABR. */
    /* Only the setup imports mutate these registers. No guest calls or
     * yields inside push/capture. Texture page ABR has its own latch. */
    const Xbox_state_GpuState *x_capture_before=&xbox_state_state;
    uint32_t x_capture_blend=xbox_submit_blend_mode();
    if(!e) unavailable("Draw_PushPrim (missing env)");
    {
        uint64_t sample_begin=timing?xbox_timing_read_tsc():0;
        uint64_t elapsed;
        uint32_t op;
        if(title_pad.active && !light_live)x_live_publish(X_live_PUSH,status79.count,0);
        consumed=push_wire_live(mapped,addr,max_len,wire,NULL,x_capture_before);
        elapsed=timing?xbox_timing_read_tsc()-sample_begin:0;
        op=x_write_gpu.last_opcode;error=x_write_gpu.last_error;
        xbox_timing_gpu_profile_add(elapsed);
        /* FT4 shares GT4 raster work and the corresponding CSV bucket. */
        if(!light_live || error!=XBOX_write_ERROR_NONE)xbox_imports_profile_record((op==0x3eu || op==0x2cu || op==0x2eu)?0x3cu:
                              (op==0x36u || op==0x26u)?0x34u:
                              (op==0x32u || op==0x22u)?0x30u:(op==0x28u || op==0x3au)?0x38u:op,elapsed,
                              error==XBOX_write_ERROR_NONE);
    }
    if(error==XBOX_write_ERROR_NONE && consumed){
        uint64_t t=timing?xbox_timing_read_tsc():0;
        if(title_pad.active && !light_live)x_live_publish(X_live_CAPTURE,status79.count,wire[0]>>24);
        extern unsigned dbg_layers_live;
        extern void dbg_packet_live(unsigned,unsigned);
        if(dbg_layers_live)dbg_packet_live(status79.count,addr);
        x_live_capture_snapshot(addr,consumed,x_capture_before,
                                0,0,x_capture_blend,wire);
        xbox_wrapped_profiler_add(X_wrapped_CAPTURE,timing?xbox_timing_read_tsc()-t:0);
        if(title_pad.active){
            if(status79.dropped || status79.bad_pointer){
                x_live_publish(X_live_FULL,status79.count,wire[0]>>24);
                unavailable("Draw_PushPrim (capture incomplete)");
            }
            if(!light_live)x_live_publish(X_live_DONE,status79.count,wire[0]>>24);
        }
    }
    if(error==XBOX_write_ERROR_NONE) return consumed;
    if(error==XBOX_write_ERROR_OPCODE) unavailable("Draw_PushPrim (unsupported GP0 opcode)");
    if(error==XBOX_write_ERROR_STATE) unavailable("Draw_PushPrim (bad GPU draw state)");
    if(error==XBOX_write_ERROR_MASK) unavailable("Draw_PushPrim (unsupported mask mode)");
    if(error==XBOX_write_ERROR_BUDGET) unavailable("Draw_PushPrim (per-flush/lifetime polygon execution budget)");
    if(error==XBOX_write_ERROR_RASTER) unavailable("Draw_PushPrim (raster validation failed)");
    unavailable("Draw_PushPrim (invalid guest packet or bridge)");
    return 0;
}


u32 w2c_env_Draw_PushPrim(struct w2c_env *e,u32 addr,u32 max_len){
    return draw_bound_live(e,addr,max_len,NULL);
}
