#include "actor.h"
unsigned actorStats_launch[4],miss_sample[4];
static unsigned emit_measure(const uint32_t *r,X_gpu_GpuVertex *v,const X_gpu_TexPatch *p,
        const X_live_Viewport *view,const float *table,int ox,int oy,unsigned corners,unsigned layer){
    unsigned clip=0,i=layer-PRIMARY_live,resolved=0;
    precision_live.submitted[i]+=corners;
    const uint16_t *face=faces_measure[r[0]];
#ifdef FUSE_pause
    // The validated actor record already describes the NV2A stream layout.
    // Assemble each unique corner once, including its terrain depth.
    const uint16_t *z=capturedZ_world[r[0]];
    int complete=frozen_world && z[0] && z[1] && z[2] && (corners==3 || z[3]);
    if(complete)clip=32;
#endif
    float firstDepth_actor=0;
    unsigned stride=p?3:r[5]==0x20?1:2;
    const uint32_t *src=r+20;
    for(unsigned j=0;j<corners;j++,src+=stride){

        Projected_measure pos;
        if(face[j]){
            pos=positions_measure[face[j]];resolved++;
        }else{
            // Keep ambiguous corners at the same centre across all materials.
            pos=(Projected_measure){(int16_t)src[1]*256,(int16_t)(src[1]>>16)*256};
        }
        precision_live.moved[i]+=!!((pos.x|pos.y)&255);
        v[j].position[0]=(pos.x+ox*256)*(view->sx/256.f)*(2.f/640.f)-1.f;
        v[j].position[1]=1.f-(pos.y+oy*256)*(view->sy/256.f)*(2.f/480.f);
        unsigned rgb=r[5]==0x20?r[20]:src[0];
        for(unsigned c=0;c<3;c++)v[j].color[c]=table[(rgb>>(8*c))&255];
#ifdef FUSE_pause
        v[j].uv[2]=complete?(j && z[j]==z[0]?firstDepth_actor:projectDepth_sky(z[j])):0;
        if(!j)firstDepth_actor=v[j].uv[2];
#else
        v[j].uv[2]=0;
#endif
        if(!p)v[j].uv[0]=v[j].uv[1]=0;
        if(p){
            unsigned uv=src[2];
            v[j].uv[0]=((int)p->atlas_x-p->u0+(int)(uv&255)+.5f)/512.f;
            v[j].uv[1]=((int)p->atlas_y-p->v0+(int)((uv>>8)&255)+.5f)/X_live_HEIGHT;
            clip|=outcode_live(v[j].position[0],v[j].position[1]);
        }
    }
    precision_live.resolved[i]+=resolved;
    if(resolved!=corners && cause_sample[r[0]])miss_sample[cause_sample[r[0]]-1]++;
    actorStats_launch[2*(layer==PLAYER_live)+(resolved!=corners)]++;
    return clip;
}

#ifdef FUSE_pause
// Called only after canonical validation. With complete depth, an opaque
// untextured triangle needs neither UV clipping nor a later CPU depth fixup.
static inline int canStream_actor(const uint32_t *r){
    if(!frozen_world || (r[5]!=0x30 && r[5]!=0x20) || r[0]>=Faces_measure)return 0;
    const uint16_t *z=capturedZ_world[r[0]],*f=faces_measure[r[0]];
    return z[0] && z[1] && z[2] && f[0] && f[1] && f[2];
}
#endif
