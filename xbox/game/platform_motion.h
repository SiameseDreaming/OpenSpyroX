#pragma once
#include "precision_history.h"
typedef struct { float r[3][3], t[3]; } Plan_motion;
static inline int valid_motion(const Camera_motion *c){
    for(int j=0;j<9;j++)if((unsigned)(c->rot[j]+4150)>8300)return 0;
    for(int i=0;i<3;i++)for(int j=0;j<=i;j++){
        int err=i==j?-4096*4096:0;
        for(int k=0;k<3;k++)err+=c->rot[i*3+k]*c->rot[j*3+k];
        if((unsigned)(err+400000)>800000)return 0;
    }
    return 1;
}
/* Reproject the current terrain towards the previous eye. The translated
 * world renderer uses (-Y,-Z,X) in four-world-unit steps and a 5/8 vertical scale.
 * Compute (old-new)*new^T to give zero motion for identical fixed-point
 * matrices even when the GTE's rotation is not exactly orthonormal. */
static inline int plan_motion(Plan_motion *p,const Camera_motion *a,const Camera_motion *b){
    if(!b->level || a->level!=b->level || a->state!=b->state || b->serial-a->serial!=1)return 0;
    if(a->page!=b->page)return 0;
    if(menu_pad(b->state))return 1;
    if((!world_render(b->state) && b->state!=12 && b->state!=11) ||
       !valid_motion(a) || !valid_motion(b))return 0;
    int d[3];
    for(int i=0;i<3;i++){
        int64_t delta=(int64_t)a->eye[i]-b->eye[i];
        if(delta < -2048 || delta > 2048)return 0;
        d[i]=(a->eye[i]>>2)-(b->eye[i]>>2);
    }
    const float f[3]={341.f,341.f*0.625f,1.f};
    for(int i=0;i<3;i++){
        const int16_t *v=a->rot+3*i;
        p->t[i]=(v[0]*d[1]+v[1]*d[2]-v[2]*d[0])*(f[i]/4096.f);
        for(int j=0;j<3;j++){
            int dot=0;
            for(int k=0;k<3;k++){
                int dr=v[k]-b->rot[i*3+k];
                if((unsigned)(dr+600)>1200)return 0;
                dot+=dr*b->rot[j*3+k];
            }
            p->r[i][j]=dot*(f[i]/(f[j]*16777216.f));
        }
    }
    return 1;
}
/* Reproject to the previous screen first. Halve the pixel displacement
 * so both refreshes cover the same distance during a horizontal turn.
 * The previous and current reciprocal depths use the same divide. */
static inline int project_frame(const Plan_motion *p,unsigned xy,unsigned depth,float *dx,float *dy,float *ratio){
    float x=(int16_t)xy-256,y=(int16_t)(xy>>16)-120;
    /* Scale both sides by depth so the projection needs one divide. */
    float z=depth?(float)depth:1.f;
    float h[3];
    for(unsigned i=0;i<3;i++){
        h[i]=p->r[i][0]*x+p->r[i][1]*y+p->r[i][2];
        if(depth)h[i]=h[i]*z+p->t[i];
    }
    if(h[2]<-0.55f*z || h[2]>0.55f*z)return 0;
    float w=.5f/(z+h[2]);
    float u=(h[0]-x*h[2])*w,v=(h[1]-y*h[2])*w;
    /* Allow peripheral movement during a yaw. The horizontal guard covers 80 pixels.
     * Near-plane and camera-cut checks still apply. */
    if(u<-80.f || u>80.f || v<-48.f || v>48.f)return 0;
    /* Average Qcurrent and Qprevious relative to Qcurrent. */
    *ratio=h[2]==0?1.f:.5f+z*w;
    *dx=u;*dy=v;
    return u!=0 || v!=0;
}
static inline int shift_motion(const Plan_motion *p,unsigned xy,unsigned depth,float *dx,float *dy){
    float ignored;
    return project_frame(p,xy,depth,dx,dy,&ignored);
}
static inline int model_shift_motion(unsigned delta,float *dx,float *dy){
    *dx=(int8_t)delta*0.125f;
    *dy=(int8_t)(delta>>8)*0.125f;
    return delta!=0;
}
typedef struct {
    /* State 0..15 and a second breakdown for rescue substates 0..7. */
    struct { unsigned captures,eligible,pairs,still,invalid,split,ready,cadence,gpu,mid,end; } by[24];
    unsigned row,queued,overlap,overlap_us,prewait,prewait_us,retries;
    unsigned submitted[16],completed[16],front_wait,front_drop;
    unsigned last_tick,last_serial,last_state;
    unsigned pairs,built,midpoints,ends,busy,late,lost,cuts,overflow;
    unsigned moved[7],work_us,budget,cadence,gpu;
    unsigned pages[5],sky_flat,toggles;
    unsigned no_hold,completed_no_hold,early_dragon,wide_actor,rot_actor,edge;
    unsigned early,recovered,expired,menu,rescue,menu_ends,rescue_ends,cache_hits;
} MotionStats_motion;
extern MotionStats_motion motion_stats_motion;
enum { DISARM_pad=0, INTERPOLATE_pad=1, REMEMBER_pad=2 };
void prepare_motion(const Camera_motion *,int);
int ready_motion(void);
int midpoint_render_motion(void);
int endpoint_render_motion(void);
/* Gameplay and rescue draws can consume two ticks without another guest
 * callback. The UI can present the frozen endpoint during worker polling.
 * Pause pages still require the original single empty handoff. */
static inline int due_input(unsigned route,int armed,unsigned holds,unsigned now,unsigned last){
    return armed && now-last<=2 && (holds==1 || (!holds && (route==1 || route==5)));
}
static inline float edge_input(float from,float to){
    /* An offscreen corner can be the last point emitted by the guest.
     * Do not pull a clipped boundary inside the visible image. */
    if(from>=1.f && to<1.f)return 1.f;
    if(from<=-1.f && to> -1.f)return -1.f;
    return to;
}
static inline int actor_offset_input(unsigned delta,unsigned packed,float *dx,float *dy){
    if(delta==0x8080u || !model_shift_motion(delta,dx,dy))return 0;
    if((packed&0xc00u)==0xc00u){*dx*=8;*dy*=8;}
    else if(packed&0x800u){*dx*=2;*dy*=2;}
    else if(packed&0x400u){*dx*=4;*dy*=4;}
    return 1;
}
static inline int on_time_motion(int armed,unsigned holds,unsigned now,unsigned last){
    return due_input(4,armed,holds,now,last);
}
typedef struct { unsigned pending,tick,bg,level,state,wide,hud,page; } Flip_motion;
static inline unsigned route_pacing(unsigned state){
    return (state==0 || state==12)?1:menu_pad(state)?4:(state==8 || state==11)?5:
           state==13?3:state==14?2:state==15?6:(state==1 || state==9)?7:0;
}
/* Presentation-only history for non-gameplay scenes. The game's VSync
 * policy is separate. A single-refresh menu update has no spare slot. */
static inline int cadence_render(const MotionStats_motion *s,const Camera_motion *c,unsigned now,unsigned holds){
    return route_pacing(c->state) && c->state==s->last_state && c->serial-s->last_serial==1u &&
           holds<=2 && now-s->last_tick<=2 && (holds || now!=s->last_tick);
}
static inline int displayed_render(uintptr_t back, unsigned front){
    return ((back^front)&0x03ffffffu)==0;

}
enum { POLL_ENDPOINT_input=3 };
static inline int poll_endpoint_input(const Flip_motion *f,unsigned now){
    return f->pending && now!=f->tick;
}
/* A second picture is only carried across a capture when both draws
 * belong to the same continuous scene. Never block a one-tick route. */
static inline int reserve_native(const Flip_motion *f,const Camera_motion *pose,unsigned step,unsigned last){
    return f->pending && f->state==pose->state && pose->level && pose->level==f->level &&
        pose->serial-last==1 && step==2 && (pose->state==0 || pose->state==12 || pose->state==8 || pose->state==11 ||
        pose->state==13 || pose->state==14 || pose->state==15 || pose->state==1 || pose->state==9);
}
static inline unsigned row_native(unsigned scene,unsigned sub){
    return scene==8 && sub<8?16+sub:scene<16?scene:15;
}
/* 1 = queued midpoint, 2 = early park, 3 = no empty park expected.
 * Never spend a guest wait. Only the UI can consume or retire the page. */
static inline int take_motion(Flip_motion *f,unsigned now,unsigned level,int valid,int busy,MotionStats_motion *s){
    if(!f->pending)return 0;
    if(!valid || level!=f->level){++s->lost;f->pending=0;return 0;}
    unsigned elapsed=now-f->tick;
    if(!elapsed){
        if(f->pending==1)++s->early;
        f->pending=2;
        return 0;
    }
    if(elapsed==1 && busy){++s->retries;return 0;}
    f->pending=0;
    if(elapsed!=1u){++s->late;++s->expired;return 0;}
    return 1;
}
