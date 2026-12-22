/* Parked batch only. The atlas has validated all UVs. Keep exceptional
 * centres and dynamic lighting on the general vertex path. */
static inline __attribute__((always_inline)) unsigned terrain_project(const uint32_t *r,
        X_gpu_GpuVertex *v,const X_gpu_TexPatch *p,const X_live_Viewport *view,
        const float *table,int ox,int oy,unsigned n){
    unsigned id=r[0],resolved=0,moved=0,clip=0;
    const uint16_t *sample=precision_live.captured[id];
    int bx=p?2*((int)p->atlas_x-p->u0)+1:0;
    int by=p?2*((int)p->atlas_y-p->v0)+1:0;
    float q[4]={1,1,1,1};
    if(p)factors_audio(id,n,q);
    #pragma GCC unroll 4
    for(unsigned j=0;j<n;j++){
        unsigned a=sample[j]&1023;
        resolved+=a!=0;
        a=a?a-1:264;
        moved+=a!=264;
        const uint32_t *w=r+20+(p?3:2)*j;
        int x=(int16_t)w[1]+ox,y=(int16_t)(w[1]>>16)+oy;
        int vx=x*16+(int)(a&31)-8,vy=y*16+(int)(a>>5)-8;
        float sx=(float)vx*(view->sx/16.f),sy=(float)vy*(view->sy/16.f);
        float xx=sx*(2.f/640.f)-1.f,yy=1.f-sy*(2.f/480.f);
        if(p)clip|=(__builtin_fabsf(xx)>1.f)|(__builtin_fabsf(yy)>1.f);
        unsigned rgb=w[0],uv=p?w[2]:0;
        float u=(float)(bx+2*(int)(uv&255))*(1.f/1024.f);
        float t=(float)(by+2*(int)((uv>>8)&255))*(0.5f/X_live_HEIGHT);
        v[j]=(X_gpu_GpuVertex){{xx,yy},{table[rgb&255],table[(rgb>>8)&255],table[(rgb>>16)&255]},
                            {u*q[j],t*q[j],q[j]-1.f}};
    }
    precision_live.changed+=moved;
    ++precision_live.polys;
    precision_live.corners+=n;
    precision_live.adjusted+=resolved;
    return clip;
}
