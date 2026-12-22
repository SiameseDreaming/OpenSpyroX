#include "../menus/inventory.h"
#include "platform_motion.h"
/* Both views live in the same fenced page. There is only one atlas, one
 * decode and one cache lifetime. The normal batch always has full priority.
 * No reads from write-combined memory, including on fallback. */
enum { MID_V_motion=X_capture_MAX_VERTICES/2, MID_R_motion=X_capture_MAX_RECORDS/2 };
static struct {
    Plan_motion plan;
    Camera_motion previous;
    unsigned build,ready,vertices,count,moved[7];
    int scroll;
    unsigned fixed_view,fixed_rotation;
    Xbox_gpu_GpuStats clip;
} mid_motion;
#include "../renderer/film_motion.h"
MotionStats_motion motion_stats_motion;
unsigned portal_moved_frame,menu_overlay_precision;
/* The endpoint is a fenced page with its own vertex list and texture.
 * Its lifetime can extend across one decode on the other page. */
static unsigned endpoint_page_native=2;
/* Neighbouring triangles frequently share a projected position. Keep a
 * small direct-mapped CPU cache with exact XY, depth and batch validation. */
/* Sixteen bytes per slot. The depth, frame generation and movement
 * flag share a tag. A complete generation wrap invalidates all slots. */
typedef struct {unsigned xy,tag;float dx,dy;} Shift_pacing;
static Shift_pacing shifts_pacing[2048] __attribute__((aligned(32)));
static float ratios_frame[2048];
unsigned uv_moved_frame;
static unsigned epoch_motion_pacing;
static inline __attribute__((always_inline)) int cached_shift_pacing(unsigned xy,unsigned z,float *dx,float *dy,float *ratio){
    ++lookups_wait;
    unsigned slot=((xy*2654435769u)>>21);
    Shift_pacing *c=shifts_pacing+slot;
    unsigned key=epoch_motion_pacing|z;
    if((c->tag&0x7fffffffu)==key && c->xy==xy){
        *dx=c->dx;*dy=c->dy;*ratio=ratios_frame[slot];
        ++motion_stats_motion.cache_hits;
        return c->tag>>31;
    }
    if(!z && mid_motion.fixed_rotation)return 0;
    float u=0,v=0;
    int moved=project_frame(&mid_motion.plan,xy,z,&u,&v,ratio);
    ratios_frame[slot]=*ratio;
    *c=(Shift_pacing){xy,key|((unsigned)moved<<31),u,v};
    *dx=u;*dy=v;
    return moved;
}
void prepare_motion(const Camera_motion *pose,int enabled){
    guard_frame=0;
    mid_motion.ready=mid_motion.build=mid_motion.count=mid_motion.vertices=0;
    mid_motion.clip.clip_fallback=0;
    memset(mid_motion.moved,0,sizeof mid_motion.moved);
    if(!enabled || !pose->level){mid_motion.previous.level=0;return;}
    if(enabled==REMEMBER_pad){mid_motion.previous=*pose;return;}
    int64_t scroll=(int64_t)mid_motion.previous.scroll-pose->scroll;
    mid_motion.scroll=pose->state==3 && (scroll==64 || scroll==-64)?(int)scroll:0;
    memcpy(shadowRotation_pause,mid_motion.previous.rot,sizeof shadowRotation_pause);
    mid_motion.build=plan_motion(&mid_motion.plan,&mid_motion.previous,pose);
    if(mid_motion.build){
        mid_motion.fixed_rotation=!memcmp(mid_motion.previous.rot,pose->rot,sizeof pose->rot);
        mid_motion.fixed_view=mid_motion.fixed_rotation && mid_motion.plan.t[0]==0 &&
                             mid_motion.plan.t[1]==0 && mid_motion.plan.t[2]==0;
    }
    guard_frame=mid_motion.build && !menu_pad(pose->state) && !mid_motion.fixed_view;
    mid_motion.previous=*pose;
    if(mid_motion.build){
        ++motion_stats_motion.pairs;
        ++motion_stats_motion.by[motion_stats_motion.row].pairs;
        epoch_motion_pacing+=65536u;
        if(epoch_motion_pacing==0x80000000u){
            memset(shifts_pacing,0,sizeof shifts_pacing);
            epoch_motion_pacing=65536u;
        }
    }
    else ++motion_stats_motion.cuts;
}
int ready_motion(void){return mid_motion.ready;}
#include "../renderer/gem.h"
static void mesh_motion(unsigned page,const uint32_t *raw,X_gpu_GpuVertex *in,
                    unsigned n,int paired,unsigned crossing,int textured,int blend,
                    const X_live_Viewport *view,unsigned base,unsigned packets,int canonical){
    /* Clipping two triangles against four edges can yield 30 vertices.
     * One material run per packet is the worst possible run count. */
    if(packets>MID_R_motion || base+30>MID_V_motion || mid_motion.vertices+30>X_capture_MAX_VERTICES-MID_V_motion){
        mid_motion.build=0;
        ++motion_stats_motion.overflow;
        return;
    }
    unsigned layer=(canonical || raw[5]==0x20) && (n==3 || paired)?captured_layer_live(raw[0]):0;
    if(layer>SPRITE_pacing || (menu_pad(mid_motion.previous.state) && layer!=SPRITE_pacing))layer=0;
    /* x_live_batch already committed the exact endpoint. Reuse only its
     * private six-corner CPU scratch, never read the write-combined page. */
    unsigned portal=layer==SKY_motion && (precision_live.captured[raw[0]][0]&0x800);
    if((layer==TERRAIN_live && mid_motion.fixed_view) ||
       (layer==SKY_motion && (portal?mid_motion.fixed_view:mid_motion.fixed_rotation)))layer=0;
    /* Inventory divider lines scroll with the labels. Leave the static
     * backdrop and unrelated lines outside the inventory state untouched. */
    if(frozen_world && heroDecal_pause(raw[0]) && n==3){
        crossing|=applyHero_campaign(in);
    }else if(frozen_world && isShadow_pause(raw[0]) && n==3){
        ++shadowStats_pause[1];
        // Reproject in the previous camera with the receiver's displacement.
        Plan_motion plan=mid_motion.plan;
        const uint16_t *d=precision_live.packet_z[raw[0]];
        if(d[0]|d[1]|d[2]){
            for(unsigned axis=0;axis<3;axis++){
                const int16_t *v=shadowRotation_pause+axis*3;
                float focal=axis==0?341.f:axis==1?341.f*.625f:1.f;
                plan.t[axis]+=(v[0]*(int16_t)d[1]+v[1]*(int16_t)d[2]-v[2]*(int16_t)d[0])*(focal/4096.f);
            }
        }
        unsigned step=(raw[5]&4)?3:2;
        for(unsigned j=0;j<3;j++){
            unsigned z=capturedZ_world[raw[0]][j];
            float dx=0,dy=0,ratio=1.f;
            if(z<=65)continue;
            project_frame(&plan,raw[21+step*j],z,&dx,&dy,&ratio);
            in[j].position[0]+=dx*(view->sx/320.f);
            in[j].position[1]-=dy*(view->sy/240.f);
            float midZ=z/ratio;
            if(midZ>65.f)in[j].uv[2]=16777215.f*(1.f-64.f/(midZ-1.f));
            crossing|=outcode_live(in[j].position[0],in[j].position[1]);
        }
    }else if(mid_motion.scroll && n==6 && raw[5]==0x50){
        /* PauseMenu_Draw keeps the header at Y=69/71. Only the row
         * rules (first baseline 123 minus 11, stride 19) travel. Check
         * both LINE_G2 endpoints before applying the viewport offset. */
        unsigned y=raw[21]>>16;
        if(y>=112 && (y-112)%19==0 && y==(raw[23]>>16)){
            float dx=mid_motion.scroll*(view->sx/640.f);
            for(unsigned j=0;j<6;j++)in[j].position[0]+=dx;
            ++mid_motion.moved[SPRITE_pacing];
        }
    }else if(layer){
        unsigned corners=paired?4:n;
        {
            unsigned moved=0;
            unsigned group_sample=(layer==PRIMARY_live || layer==SECONDARY_live || layer==SPRITE_pacing)?gemFace_sample[raw[0]]:0;
            const GemMotion_sample *gem=group_sample?gems_sample+group_sample:NULL;
            if(gem){
                gemStats_sample[2]++;
                if(!gem->matched)gemStats_sample[3]++;
            }
            int projective=layer==TERRAIN_live && textured &&
                (in[0].uv[2]!=0 || in[1].uv[2]!=0 || in[2].uv[2]!=0 ||
                 (corners==4 && in[3].uv[2]!=0));
            /* Flat sky triangles use one shared colour and contiguous XY.
             * Use identical keys and projection for the adjoining G3 faces. */
            unsigned stride=raw[5]==0x20?1:(raw[5]&4)?3:2;
            if(layer==SKY_motion && stride==1)++motion_stats_motion.sky_flat;
            /* Most corners in a camera pan are textured terrain. Keep the
             * actor, sky and sprite branches out of this inner loop. */
            if(layer==TERRAIN_live && textured && stride==3){
                const uint16_t *depth=precision_live.packet_z[raw[0]];
                float sx=view->sx*(2.f/640.f),sy=view->sy*(2.f/480.f);
                unsigned adjusted=0,edges=0;
                for(unsigned j=0;j<corners;j++){
                    float dx,dy,ratio=1.f;
                    int travel=cached_shift_pacing(raw[21+3*j],depth[j],&dx,&dy,&ratio);
                    X_gpu_GpuVertex *v=in+j;
                    if(projective && ratio!=1.f){
                        v->uv[0]*=ratio;v->uv[1]*=ratio;
                        v->uv[2]=(v->uv[2]+1.f)*ratio-1.f;
                        ++adjusted;
                    }
                    if(!travel)continue;
                    float x=v->position[0]+dx*sx,from=v->position[1],to=from-dy*sy;
                    float y=edge_input(from,to);
                    edges+=y!=to;
                    v->position[0]=x;v->position[1]=y;
                    crossing|=(__builtin_fabsf(x)>1.f)|(__builtin_fabsf(y)>1.f);
                    ++moved;
                }
                uv_moved_frame+=adjusted;
                motion_stats_motion.edge+=edges;
            }else for(unsigned j=0;j<corners;j++){
                float dx,dy,ratio=1.f;
                unsigned z=layer==SKY_motion && !portal?0:precision_live.packet_z[raw[0]][j];
                if(layer==TERRAIN_live || layer==SKY_motion){
                    int travel=cached_shift_pacing(raw[21+j*stride],z,&dx,&dy,&ratio);
                    /* Preserve U,V at each vertex while updating perspective
                     * weights for the halfway camera, before clipping. */
                    if(projective && ratio!=1.f){
                        in[j].uv[0]*=ratio;in[j].uv[1]*=ratio;in[j].uv[2]=(in[j].uv[2]+1.f)*ratio-1.f;
                        ++uv_moved_frame;
                    }
                    if(!travel)continue;
                }else if(layer==SPRITE_pacing && !gem){
                    if(mid_motion.previous.state==3)z=inventoryDelta_ui(z,mid_motion.scroll);
                    if(!z)continue;
                    dx=(int8_t)z*.5f;dy=(int8_t)(z>>8)*.5f;
                }else if(gem && layer==SPRITE_pacing){
                    if(!z || z>1024){gemStats_sample[5]++;continue;}
                    const Frozen_pause *p=frozenGem_pause+z-1;
                    dx=p->dx;dy=p->dy;
                    if(p->halfZ>65.f)in[j].uv[2]=16777215.f*(1.f-64.f/(p->halfZ-1.f));
                }else if(gem){
                    // Unmatched models hold together for one frame. Do not
                    // rotate individual corners independently on a history miss.
                    dx=gem->dx;dy=gem->dy;
                }else if(layer==PRIMARY_live || layer==SECONDARY_live){
                    unsigned packed=precision_live.captured[raw[0]][j];
                    if(filmShift_render(raw[0],j,&dx,&dy)){
                        // Authored camera-space midpoint was frozen before the worker resumed.
                    }else if(z==0x8080u){
                        /* Missing model history has no trustworthy depth.
                         * Only rotate, never infer translation or animation. */
                        if(!cached_shift_pacing(raw[21+j*stride],0,&dx,&dy,&ratio))continue;
                        ++motion_stats_motion.rot_actor;
                    }else{
                        if(!actor_offset_input(z,packed,&dx,&dy))continue;
                        motion_stats_motion.wide_actor+=!!(packed&0xc00u);
                    }
                }else if(!model_shift_motion(z,&dx,&dy))continue;
                float endpointX_sample=in[j].position[0];
                in[j].position[0]+=dx*(view->sx*(2.f/640.f));
                float from=in[j].position[1],to=from-dy*(view->sy*(2.f/480.f));
                if(layer==TERRAIN_live || layer==SKY_motion){
                    float bound=edge_input(from,to);
                    motion_stats_motion.edge+=bound!=to;
                    to=bound;
                }
                in[j].position[1]=to;
                if(gem){
                    gemStats_sample[4]++;
                    float ex=(in[j].position[0]-endpointX_sample)-dx*(view->sx*(2.f/640.f));
                    float ey=(from-to)-dy*(view->sy*(2.f/480.f));
                    if(__builtin_fabsf(ex)>0.00001f || __builtin_fabsf(ey)>0.00001f)gemStats_sample[5]++;
                }
                /* Only a non-zero flag is consumed here. The clipper
                 * computes both triangles' actual plane masks itself. */
                if(textured && !crossing)crossing=outcode_live(in[j].position[0],in[j].position[1]);
                ++moved;
            }
            if(portal && moved)++portal_moved_frame;
            mid_motion.moved[layer]+=moved;
        }
    }
    unsigned first=mid_motion.vertices;
    X_gpu_GpuVertex *dst=vertex_pages[page]+MID_V_motion+first;
    if(crossing){
        if(paired)expand_live(in);
        n=clip_view_native(dst,in,n,X_capture_MAX_VERTICES-MID_V_motion-first,&mid_motion.clip,0);
    }else{
        stream_triangle_live(dst,in);
        if(n==6)stream_triangle_live(dst+3,in+(paired?1:3));
    }
    if(n){
        mid_motion.vertices+=n;
        X_gpu_Run *r=runs[page]+MID_R_motion+mid_motion.count;
        if(first!=midHudVertex_pause[page] && (blend<2 || !textured) && mid_motion.count && r[-1].blend==blend &&
           r[-1].textured==textured && r[-1].end==first)r[-1].end+=n;
        else{
            *r=(X_gpu_Run){first,first+n,textured,blend};
            ++mid_motion.count;
        }
    }
}
static void finish_motion(void){
    if(!mid_motion.build)return;
    if((!mid_motion.count && !frozen_world) || (!frozen_world && !(menu_overlay_precision && menu_pad(mid_motion.previous.state)) && !mid_motion.moved[TERRAIN_live] &&
       !mid_motion.moved[PLAYER_live] && !mid_motion.moved[PRIMARY_live] && !mid_motion.moved[SECONDARY_live] && !mid_motion.moved[SPRITE_pacing] && !mid_motion.moved[SKY_motion])){
        ++motion_stats_motion.by[motion_stats_motion.row].still;return;
    }
    if(stats.overflow || stats.invalid || stats.missing_textures || stats.unsupported ||
       (stats.fade_count && mid_motion.previous.state==0) || stats.clip_fallback || mid_motion.clip.clip_fallback){
        ++motion_stats_motion.by[motion_stats_motion.row].invalid;return;
    }
    ++motion_stats_motion.by[motion_stats_motion.row].ready;
    for(unsigned i=1;i<7;i++)motion_stats_motion.moved[i]+=mid_motion.moved[i];
    ++motion_stats_motion.built;
    mid_motion.ready=1;
}
