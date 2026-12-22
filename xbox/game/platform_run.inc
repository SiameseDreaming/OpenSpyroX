#include "native_copy.h"
/* Read the checked wire directly for both destinations. Do not reload
 * just-written capture bytes to build the independent pause replay.
 * Keep the copies outside the register-heavy traversal loop. */
static inline __attribute__((always_inline)) void duplicate_wire(uint32_t *capture,
        uint32_t *replay,const uint8_t *wire){
    /* Load one complete block before either store. No floating point
     * arithmetic, alignment assumption or extra read beyond the packet. */
#if defined(__SSE__)
    typedef float Block_wire __attribute__((vector_size(16)));
#else
    typedef struct {uint32_t words[4];} Block_wire;
#endif
    Block_wire block;
    __builtin_memcpy(&block,wire,16);
    __builtin_memcpy(capture,&block,16);
    __builtin_memcpy(replay,&block,16);
}
static __attribute__((noinline)) void publish_wire(unsigned index,
        uint32_t *w,const uint8_t *wire,unsigned n,const X_live_Draw *state){
    X_live_Draw *saved=entry_atlas(index);
    _Static_assert(sizeof(X_live_Draw)==64 && __builtin_offsetof(X_live_Draw,ox)==48,"replay record size");
    duplicate_wire(w,saved->words,wire);
    duplicate_wire(w+4,saved->words+4,wire+16);
    if(n==9){
        uint32_t tail=readWireWord(wire,8);
        w[8]=tail;saved->words[8]=tail;
    }else duplicate_wire(w+8,saved->words+8,wire+32);
    block_resident((uint8_t *)saved+48,(const uint8_t *)state+48,16);
}
/* Only the direct GT3/GT4 path can fold texture and queue checks
 * together. A page is 1, 2 or 4 blocks of 64 words. A palette occupies
 * 1 or 16 blocks of 16 words. Require the entire range inside [512,1024).
 * Direct RGB has no palette. Unknown bits, depth 3, texture windows and
 * every unsafe source return to the original handler at the same tag. */
static inline __attribute__((always_inline)) int texture_resident(const void *w,
        unsigned vertices,int32_t ox,int32_t oy,unsigned window){
    unsigned page=readWireWord(w,5)>>16,depth=(page>>7)&3u;
    if(window || page>0x7ffu || depth==3u ||
       (page&15u)-8u>8u-(1u<<depth))return 0;
    if(depth<2 && ((readWireWord(w,2)>>16)&63u)-32u>(depth?16u:31u))return 0;
    return fits_resident(w,ox,oy,vertices);
}
/* Called with the entire 256 KiB OT and a separate 48-byte guest frame
 * already mapped by the trampoline. Only consume complete single-polygon
 * tags. A state change, hazard or invalid record leaves the cursor on the
 * original packet, with all earlier successful submissions intact. */
#include "../renderer/terrain.inc"
unsigned run_stats_live[3]; /* runs, textured polygons, untextured polygons */
struct w2c_env;
uint32_t direct_run_live(struct w2c_env *env,const uint8_t *ot,uint8_t *frame,uint32_t *cursor){
    extern volatile uint32_t x_gte_profile;
    extern unsigned dbg_layers_live;
    const Xbox_state_GpuState *s=&xbox_state_state;
    if(!env || !ot || !frame || !cursor || !light_live || x_gte_profile || x_worker_enabled ||
       dbg_layers_live || x_live_enabled!=2 || !xbox_backend_skip_enabled() ||
       status79.full || status79.dropped || status79.bad_pointer ||
       xbox_mask_mask_set() || xbox_mask_mask_check() ||
       !s->start_calls || !s->end_calls || s->bad_area_coords || s->bad_window_dims ||
       s->area_x0>s->area_x1 || s->area_y0>s->area_y1 || s->area_x1>=512 || s->area_y1>=512 ||
       intersects_live(s->area_x0,s->area_y0,s->area_x1-s->area_x0+1,s->area_y1-s->area_y0+1))return 0;
    /* No accepted command changes offsets or texture windows. */
    int32_t ox=(int32_t)s->offset_x,oy=(int32_t)s->offset_y;
    if(ox< -1024 || ox>1023 || oy< -512 || oy>511)return 0;
    unsigned window=s->win_x|s->win_y|s->win_w|s->win_h;
    /* All accepted draws are non-yielding. Budget each one for one
     * capture and one batch entry. Only textures consume replay space. */
    unsigned count=status79.count,accepted=x_write_gpu.accepted,batch=xbox_queue_batch_pending();
    if(count>=X_capture_MAX_RECORDS || batch>=XBOX_queue_BATCH_MAX ||
       (x_sample_ceiling && accepted>=x_sample_ceiling))return 0;
    unsigned limit=X_capture_MAX_RECORDS-count;
    if(limit>256)limit=256;
    if(limit>XBOX_queue_BATCH_MAX-batch)limit=XBOX_queue_BATCH_MAX-batch;
    if(x_sample_ceiling && limit>x_sample_ceiling-accepted)limit=x_sample_ceiling-accepted;
    /* At counter wrap use the scalar preview rules for this run. */
    if(x_packet_calls>UINT32_MAX-limit)return 0;
    unsigned done=0,textured=0,total_words=0,blend_count=0;
    unsigned addr=0,n=0,op=0;
    unsigned first_preview=0,gt3=0,gt4=0,g4=0;
    _Static_assert(XBOX_packet_MAX_PACKET_WORDS>=12,"direct wire limit");
    /* Canonical G3/G4/GT3/GT4 need no expansion. Capture the invariant
     * viewport, window and zero masks once. Blend changes per polygon. */
    const uint32_t header[13]={s->area_x0,s->area_y0,s->area_x1,s->area_y1,
        s->offset_x,s->offset_y,s->texpage_mode,s->win_x,s->win_y,s->win_w,s->win_h,0,0};
    /* No upload, replay, yield or state change occurs inside an accepted
     * prefix. Only GT3/GT4 emit deferred commands, all with this state.
     * Keep full replay bytes and commit one span at the end. */
    const unsigned start_atlas=x_live.pending;
    const X_live_Draw state_atlas={.ox=s->offset_x,.oy=s->offset_y,
        .x0=s->area_x0,.y0=s->area_y0,.x1=s->area_x1,.y1=s->area_y1};
    while(done<limit && start_atlas+textured<X_live_TITLE_CAP){
        uint32_t off=*cursor-(SPYRO_MODULE_BASE+720064u);
        if((off&3) || off>262144u-12)break;
        const uint8_t *rec=ot+off;
        unsigned length;__builtin_memcpy(&length,rec+4,4);
        unsigned code=rec[11];
        if(!length || length>(262144u-off-8)/4 || length!=wire_words_live[code])break;
        uint32_t *r=records[count+done],*w=r+20;
        Xbox_triangle_Stats raster;
        switch(code){
        case 0x34:case 0x36:
        case 0x3c:case 0x3e:break;
        case 0x30:block_resident(w,rec+8,24);break;
        case 0x38:block_resident(w,rec+8,32);break;
        default:goto finish;
        }
        if(code&4){
            if(!texture_resident(rec+8,3+!!(code&8u),ox,oy,window))break;
        }else if(!opaque_live(w,code,s,&raster))break;
        /* Commit only after complete preflight. Preserve the pre-latch
         * blend value and the stack word observed by DispatchPackets. */
        addr=*cursor+8;n=length;op=code;
        unsigned blend=xbox_submit_blend_mode();
        /* The span, exact wire length and operation passed preflight.
         * Only the first preview needs a copy in light mode. Publish
         * subsequent bookkeeping together at the non-yielding exit. */
        if(!x_packet_calls){
            if(!x_live_packet(addr,n,rec+8,n))__builtin_trap();
            first_preview=1;
        }
        if(op&4){
            /* The same safety predicate as x_live_enqueue was checked above.
             * Replay retains its own bytes across VSync, readback and pause. */
            publish_wire(start_atlas+textured,w,rec+8,n,&state_atlas);
            unsigned page=readWireWord(rec+8,5)>>16;
            if(n==9){
                ++x_draw_gt3_count;
                if(op&2u)++x_live_semi[(page>>5)&3u];
                gt3=count+done+1;
            }else{
                ++x_texture_gt4_count;
                if(op&2u)++x_live_gt4_semi;
                gt4=count+done+1;
            }
            x_submit_latch_texture_page(page);
            ++textured;
        }else{
            xbox_backend_skip_record(op);
            x_write_gpu.degenerate+=raster.degenerate;x_write_gpu.clipped+=raster.clipped;
            if(n==6)++x_render_g3_count;
            else{
                ++x_surface_quad_count;x_surface_quad_degenerate+=raster.degenerate;
                g4=count+done+1;
            }
        }
        r[0]=count+done;r[1]=status79.vblanks;r[2]=status79.flushes;
        r[3]=addr;r[4]=n;r[5]=op;
        block_resident(r+6,header,sizeof header);
        r[19]=blend;
        if(n==6)__builtin_memset(w+6,0,24);
        else if(n==8)__builtin_memset(w+8,0,16);
        else if(n==9)__builtin_memset(w+9,0,12);
#ifdef X_live_SUBPIXEL
        /* Count, length and opcode already checked against the wire. */
        _Static_assert(X_capture_MAX_RECORDS<=PRECISION_SLOTS_live,"precision capacity");
        capture_bench(count+done,addr,rec+8,op);
#endif
        blend_count+=(op>>1)&1;
        total_words+=n;
        __builtin_memcpy(cursor,rec,4);
        ++done;
    }
finish:
    if(done){
        /* No observer inside this loop. Publish the entire committed prefix
         * before returning to a state command, fallback or worker park. */
        if(textured){
            extra_atlas[slot_atlas(start_atlas)]=(uint8_t)(textured-1);
            x_live.pending=start_atlas+textured;
            if(x_live.pending>x_live.peak)x_live.peak=x_live.pending;
            x_live.queued+=textured;
            ++x_live.spans_atlas;
            x_live.grouped_atlas+=textured;
        }
        unsigned batched=done-first_preview;
        x_packet_calls+=batched;
        x_bridge_stats.packet_attempts+=batched;
        x_bridge_stats.packet_valid+=batched;
        x_bridge_stats.packet_last_addr=addr;
        x_bridge_stats.packet_last_bounded_words=n;
        if(gt3)for(unsigned j=0;j<3;j++)x_draw_last_uv[j]=records[gt3-1][22+3*j];
        if(gt4)for(unsigned j=0;j<4;j++)x_texture_last_uv[j]=records[gt4-1][22+3*j];
        if(g4)for(unsigned j=0;j<4;j++){
            x_surface_quad_rgb[j]=records[g4-1][20+2*j]&0xffffffu;
            x_surface_quad_xy[j]=records[g4-1][21+2*j];
        }
        status79.count=count+done;status79.blend_packets+=blend_count;
        __builtin_memcpy(frame+36,records[count+done-1]+20,4);
        x_write_gpu.calls+=done;x_write_gpu.accepted+=done;x_write_gpu.consumed_words+=total_words;
        x_write_gpu.last_guest_addr=addr;x_write_gpu.last_max_words=n;x_render_last_consumed=n;
        x_write_gpu.last_opcode=op;x_write_gpu.last_error=XBOX_write_ERROR_NONE;
        /* In light mode these profilers record a zero-cycle sample. */
        x_timing_gpu.calls+=done;x_wrapped_running_totals.calls[X_wrapped_CAPTURE]+=done;
        ++run_stats_live[0];run_stats_live[1]+=textured;run_stats_live[2]+=done-textured;
    }
    return done;
}
