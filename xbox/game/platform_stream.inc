#include "platform_groups.h"
#include "platform_bg.h"
#include "platform_trace.h"
/* Called on the UI thread during one real VSync park. Reuse the same
 * backbuffer until all batches are ready. Only main performs the flip. */
static int x_live_idle(void){
    DWORD started=GetTickCount();
    while(pb_busy())if((DWORD)(GetTickCount()-started)>=1000u)return 0;
    return 1;
}
static void x_live_add_batch(Xbox_gpu_GpuStats *dst,const Xbox_gpu_GpuStats *src){
    dst->packets+=src->packets;dst->vertices+=src->vertices;
    dst->hidden_vertices+=src->hidden_vertices;
    dst->alpha_skipped+=src->alpha_skipped;
    dst->runs+=src->runs;dst->arrays+=src->arrays;
    dst->atlas_cycles+=src->atlas_cycles;dst->decode_cycles+=src->decode_cycles;
    dst->atlas_ms+=src->atlas_ms;dst->decode_ms+=src->decode_ms;
    dst->submit_ms+=src->submit_ms;
    dst->textured_packets+=src->textured_packets;dst->valid_textured+=src->valid_textured;
    dst->texture_window_packets+=src->texture_window_packets;
    dst->patches+=src->patches;
    if(src->atlas_height>dst->atlas_height)dst->atlas_height=src->atlas_height;
    if(src->fade_count)dst->fade_rgb=src->fade_rgb;
    dst->fade_count+=src->fade_count;
    dst->additive+=src->additive;
    dst->opaque_hits+=src->opaque_hits;dst->alternate+=src->alternate;
    dst->clipped+=src->clipped;dst->clip_fallback+=src->clip_fallback;
    if(src->in_span>dst->in_span)dst->in_span=src->in_span;
    if(src->out_span>dst->out_span)dst->out_span=src->out_span;
    dst->culled+=src->culled;dst->batches+=src->batches;
    dst->probes+=src->probes;dst->layers+=src->layers;dst->covered+=src->covered;
}
uint32_t x_live_bg_rgb,x_live_colored;
void x_live_background(uint32_t word){
    x_live_bg_rgb=x_live_rgb(word);
    if(x_live_bg_rgb)++x_live_colored;
}
int x_live_drawn;
uint32_t x_live_splits,x_live_groups;
int xbox_gpu_gpu_capture_frame(uint32_t count){
    ++capture_match;
    memset(miss_sample,0,sizeof miss_sample);
    memset(actorStats_launch,0,sizeof actorStats_launch);
    x_live_drawn=0;
    extern unsigned fast_stream;
    int spill=count>X_capture_MAX_RECORDS;
    unsigned groups=0,hits=0,saved=0,bright=0;
    Xbox_gpu_GpuStats total={0};
    total.frames=stats.frames+1;
    if(!spill){
        int result=x_live_batch(count);
        if(result!=2)return result;
        total.atlas_cycles=stats.atlas_cycles;
        total.atlas_ms=stats.atlas_ms;
        if(count<=1)goto fail;
    }
#ifdef X_native_MOTION
    /* A split may reuse both pages. No partial view can be published. */
    mid_motion.ready=mid_motion.build=0;
#endif
    X_capture_CaptureStatus cs=xbox_capture_capture_status();
    if(count>X_live_LIMIT || count!=cs.count || cs.bad_pointer || cs.dropped)goto fail;
    int balanced=!spill;
    for(unsigned first=0;first<count;){
        unsigned n=group_live(count,first,balanced);
        x_live_view(first);
        /* A group may span several texture sets. Retry smaller ranges
         * before submission, never draw a color-only substitute. */
        for(;;){
            if(!x_live_idle())goto fail;
            int result=x_live_batch(n);
            if(result==1)break;
            if(!result && !spill && stats.alpha_skipped==n && !stats.vertices &&
               stats.packets==n && !stats.alloc_fail)break;
            if(result!=2 || n<=1)goto fail;
            total.atlas_cycles+=stats.atlas_cycles;
            total.atlas_ms+=stats.atlas_ms;
            balanced=0;
            n=n>1024?1024:n/2;
        }
        if(stats.packets!=n || stats.invalid || stats.overflow || stats.alloc_fail ||
           stats.unsupported || (spill && stats.alpha_skipped) || stats.missing_textures)goto fail;
        if(fast_stream==2){
            /* Keep validating and decoding every spill group in CPU mode.
             * Do not submit the last batch as if it were a complete frame. */
            groups+=!!stats.vertices;
            stats.arrays=stats.submit_ms=0;
        }else{
    #ifdef X_native_MOTION
            extern int writable_render(void);
            if(!first && !writable_render())goto fail;
    #endif
            pb_reset();pb_target_back_buffer();
            if(!first){
                pb_fill(0,0,pb_back_buffer_width(),pb_back_buffer_height(),x_live_bg_rgb);
                pb_erase_depth_stencil_buffer(0,0,pb_back_buffer_width(),pb_back_buffer_height());
            }
            if(stats.vertices){
                continuation_world=groups!=0;
                int ok=xbox_gpu_gpu_render();
                continuation_world=0;
                if(!ok)goto fail;
                ++groups;
            }else stats.arrays=stats.submit_ms=0;
        }
        hits+=x_live_hits;saved+=x_live_saved;bright+=x_live_bright;
        x_live_add_batch(&total,&stats);
        first+=n;
    }
    if(!x_live_idle())goto fail;
    if(!groups)goto fail;
    if(!spill){++x_live_splits;x_live_groups+=groups;}
    x_live_view(0);
    x_live_hits=hits;x_live_saved=saved;x_live_bright=bright;
    total.ready=1;stats=total;x_live_drawn=fast_stream!=2;
    return 1;
fail:
    x_live_note("stream_failed",total.packets,count);
    x_live_view(0);stats.ready=0;
    return 0;
}
