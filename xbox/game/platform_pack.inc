/* Stable 20-bit keys cover padded areas, height/width and all Morton
 * page origins. Equal keys retain discovery order. UI-thread scratch. */
static void order_keys_live(const uint32_t *keys,unsigned n,uint16_t *ids){
    static uint16_t offsets[1024],temp[X_gpu_MAX_PATCHES];
    for(unsigned shift=0;shift<=10;shift+=10){
        memset(offsets,0,sizeof offsets);
        for(unsigned i=0;i<n;i++)++offsets[(keys[i]>>shift)&1023];
        unsigned base=0;
        for(unsigned i=0;i<1024;i++){
            unsigned count=offsets[i];offsets[i]=base;base+=count;
        }
        for(unsigned i=0;i<n;i++){
            unsigned id=shift?temp[i]:i;
            (shift?ids:temp)[offsets[(keys[id]>>shift)&1023]++]=id;
        }
    }
}
/* UI thread only. Stage a complete replacement so failure preserves the
 * original shelf layout, including which patches were rejected. */
unsigned x_live_skyline;
static int x_live_pack(X_gpu_TexFrame *out,uint32_t *order,int by_height){
    static uint16_t top[X_gpu_ATLAS_DIM],ids[X_gpu_MAX_PATCHES];
    static uint16_t px[X_gpu_MAX_PATCHES],py[X_gpu_MAX_PATCHES];
    static uint32_t area[X_gpu_MAX_PATCHES];
    unsigned height=0,total=0;
    for(unsigned i=0;i<out->patches;i++){
        const X_gpu_TexPatch *p=&out->patch[i];
        area[i]=(patch_width(p)+2u)*(patch_height(p)+2u);
        total+=area[i];
        if(total>X_gpu_ATLAS_DIM*X_live_HEIGHT)return 0;
        if(by_height)area[i]=(patch_height(p)<<10)+patch_width(p);
    }
    /* Reject impossible area before doing any insertion sorting. */
    if(out->patches>=128){
        for(unsigned i=0;i<out->patches;i++)area[i]=0xfffffu-area[i];
        order_keys_live(area,out->patches,ids);
    }else for(unsigned i=0;i<out->patches;i++){
        unsigned j=i;
        while(j && area[ids[j-1]]<area[i]){
            ids[j]=ids[j-1];
            --j;
        }
        ids[j]=i;
    }
    static uint16_t edge[X_gpu_ATLAS_DIM];
    for(unsigned k=0;k<X_gpu_ATLAS_DIM;k++)edge[k]=X_gpu_ATLAS_DIM;
    memset(top,0,sizeof top);
    for(unsigned i=0;i<out->patches;i++){
        unsigned id=ids[i];
        const X_gpu_TexPatch *p=&out->patch[id];
        unsigned w=patch_width(p)+2u,h=patch_height(p)+2u;
        unsigned best=X_live_HEIGHT-h+1u,left=0;
        /* The highest overlapping run still blocks every later start
         * before its end. Jump between constant-height spans, preserving
         * lowest y and then leftmost x, even on partial overlap. */
        for(unsigned x=0;x+w<=X_gpu_ATLAS_DIM && best;){
            unsigned y=0,next=edge[x];
            for(unsigned k=x;k<x+w;k=edge[k]){
                if(top[k]>=y){
                    y=top[k];next=edge[k];
                    if(y>=best)break;
                }
            }
            if(y<best){best=y;left=x;}
            x=next;
        }
        if(best+h>X_live_HEIGHT)return 0;
        px[id]=left+1;py[id]=best+1;
        for(unsigned x=left;x<left+w;x++){top[x]=best+h;edge[x]=left+w;}
        if(height<best+h)height=best+h;
    }
    /* Cache comparisons require increasing (y,x), not placement order.
     * Packet-to-patch indices must remain unchanged. */
    for(unsigned i=0;i<out->patches;i++){
        X_gpu_TexPatch *p=&out->patch[i];
        p->atlas_x=px[i];p->atlas_y=py[i];p->valid=1;
        if(out->patches>=128){area[i]=location_live(p);continue;}
        unsigned j=i;
        while(j && location_live(&out->patch[order[j-1]])>location_live(p)){
            order[j]=order[j-1];
            --j;
        }
        order[j]=i;
    }
    if(out->patches>=128){
        order_keys_live(area,out->patches,ids);
        for(unsigned i=0;i<out->patches;i++)order[i]=ids[i];
    }
    out->atlas_height=height;
    return 1;
}

/* Last resort only. Merge identical sources when the bounding rectangle
 * costs less than the two padded rectangles. Preserve all original UVs.
 * No packet IDs change until the entire replacement fits. */
static unsigned x_live_area(const X_gpu_TexPatch *p){
    return (patch_width(p)+2u)*(patch_height(p)+2u);
}
static int x_live_merge(X_gpu_TexFrame *out,uint32_t *order,unsigned packets,int live,
                      const X_live_Page *prior,uint16_t *heads,uint16_t *next){
    /* Reuse discovery scratch. Only compatible source and palette pairs
     * can merge. Append in original order so equal savings pick the same
     * rectangle even on a collision. Zero terminates each one-based list. */
    static uint16_t tails[512];
    memset(heads,0,512*sizeof *heads);
    static X_gpu_TexPatch saved[X_gpu_MAX_PATCHES];
    static uint16_t map[X_gpu_MAX_PATCHES];
    unsigned original=out->patches,used=0;
    memcpy(saved,out->patch,original*sizeof *saved);
    for(unsigned i=0;i<original;i++){
        X_gpu_TexPatch p=saved[i],winner=p;
        unsigned best=0,id=used;
        unsigned key=p.tpage|((unsigned)p.clut<<16);
        unsigned bucket=((key*0x9e3779b1u)>>23)^p.stp;
        for(unsigned link=heads[bucket];link;link=next[link-1]){
            unsigned j=link-1;
            const X_gpu_TexPatch *q=&out->patch[j];
            if(q->tpage!=p.tpage || q->clut!=p.clut || q->stp!=p.stp)continue;
            X_gpu_TexPatch r=*q;
            if(p.u0<r.u0)r.u0=p.u0;
            if(p.v0<r.v0)r.v0=p.v0;
            if(p.u1>r.u1)r.u1=p.u1;
            if(p.v1>r.v1)r.v1=p.v1;
            unsigned separate=x_live_area(q)+x_live_area(&p),combined=x_live_area(&r);
            if(separate>combined+best){
                winner=r;best=separate-combined;id=j;
            }
        }
        if(id==used){
            unsigned link=++used;
            next[id]=0;
            if(heads[bucket])next[tails[bucket]-1]=link;
            else heads[bucket]=link;
            tails[bucket]=link;
        }
        map[i]=(uint16_t)id;
        out->patch[id]=winner;
    }
    out->patches=(uint16_t)used;
    /* A different placement order can fit tall narrow patches between
     * wider shelves. Only retry live overflow, never mutate on failure. */
    int fit=0;
    if(prior && prior->merged){
        /* Packet IDs still refer to the old list. Reindex the winners
         * for placement only, then commit the remap after a complete fit. */
        static uint32_t staged[X_gpu_MAX_PATCHES];
        memset(heads,0,512*sizeof *heads);
        for(unsigned i=0;i<used;i++){
            const X_gpu_TexPatch *p=&out->patch[i];
            unsigned b=bucket_live(p->tpage,p->clut,p->u0,p->v0,p->u1,p->v1);
            next[i]=heads[b];heads[b]=i+1;
            staged[i]=i;
        }
        fit=retain_live(prior,out,staged,heads,next,NULL);
        if(fit)memcpy(order,staged,used*sizeof *order);
    }
    if(!fit && used!=original)fit=x_live_pack(out,order,0);
    if(!fit && live && x_live_pack(out,order,1)){
        fit=1;x_live_skyline=4;
    }
    if(!fit){
        memcpy(out->patch,saved,original*sizeof *saved);
        out->patches=(uint16_t)original;
        return 0;
    }
    for(unsigned i=0;i<packets;i++){
        unsigned id=out->packet_patch[i];
        if(id<original)out->packet_patch[i]=map[id];
    }
    return 1;
}
