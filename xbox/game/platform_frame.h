#pragma once
#include <stdint.h>
#include <stdio.h>
/* One interval ends at the same park as TITLE. Submission can occur
 * inside capture on streamed frames. Audio is nested in the worker. */
typedef struct {
    uint32_t frame,state,wall,elapsed,worker,capture,vbl,submit,stream,present;
    uint32_t waits,busy,parks,blocks,mix,cd;
} Frame_live;
static uint32_t empty_vbl_frame;
static unsigned char empty_reason_view,submissions_motion;
static Frame_live pending_frame_live,frames_live[1200];
static unsigned frame_count_live;
static uint64_t boundary_live,resumed_live;
static uint32_t gpu_start_live;
static void close_frame_live(uint64_t now,uint32_t gpu,unsigned frame,unsigned state,unsigned wall,int keep){
    Frame_live *r=&pending_frame_live;
    if(keep && boundary_live){
        r->frame=frame;r->state=state;r->wall=wall;
        r->elapsed=(uint32_t)(now-boundary_live);
        r->submit=gpu-gpu_start_live;
        frames_live[frame_count_live++%1200]=*r;
    }
    boundary_live=now;gpu_start_live=gpu;
    empty_vbl_frame=empty_reason_view=submissions_motion=0;
    pending_frame_live=(Frame_live){0};
}
static int write_frames_live(FILE *f){
    if(fprintf(f,"frame,state,wall_ms,elapsed_cycles,resume_to_park_cycles,park_to_boundary_cycles,vbl_cycles,submit_cycles,submit_in_capture_cycles,present_cycles,vbl_waits,due_busy,parks,mix_blocks,mix_cycles,cd_cycles\n")<0)return 0;
    for(unsigned i=frame_count_live>1200?frame_count_live-1200:0;i<frame_count_live;i++){
        const Frame_live *r=&frames_live[i%1200];
        if(fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            r->frame,r->state,r->wall,r->elapsed,r->worker,r->capture,r->vbl,r->submit,
            r->stream,r->present,r->waits,r->busy,r->parks,r->blocks,r->mix,r->cd)<0)return 0;
    }
    return 1;
}
