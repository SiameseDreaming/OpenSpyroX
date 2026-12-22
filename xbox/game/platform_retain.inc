#include "platform_dirty.h"
static int current_live_page(const X_live_Page *page){
    if(page->revision==revision_live)return 1;
#ifdef X_live_DIRTY_TILES
    if(page->live && page->revision<revision_live && dirty_live.last==revision_live &&
       page->revision>=dirty_live.all)return 1;
#endif
    return 0;
}
#ifdef X_live_DIRTY_TILES
/* While parked the source revision cannot change. Use one envelope of
 * recent writes per page, then verify overlaps with the original checker.
 * Cache only successful palette checks for this build and revision. */
static Write_live bounds_tracked;
static unsigned clean_palette_tracked[16];
static int tracked_tracked;
static void track_tracked(const X_live_Page *page){
    tracked_tracked=0;
    if(!page || page->revision==revision_live || dirty_live.last!=revision_live ||
       page->revision<dirty_live.all || revision_live-page->revision>WRITE_HISTORY_live)return;
    Write_live b={1024,512,0,0};
    for(unsigned i=0;i<revision_live-page->revision;i++){
        Write_live w=dirty_live.recent[(revision_live-i)%WRITE_HISTORY_live];
        if(w.x>=w.end || w.y>=w.bottom || w.end<=512)continue;
        if(w.x<b.x)b.x=w.x;
        if(w.y<b.y)b.y=w.y;
        if(w.end>b.end)b.end=w.end;
        if(w.bottom>b.bottom)b.bottom=w.bottom;
    }
    bounds_tracked=b;
    zero_audio(clean_palette_tracked,sizeof clean_palette_tracked);
    tracked_tracked=1;
}
static inline int source_tracked(uint64_t revision,unsigned x,unsigned y,unsigned end,unsigned bottom){
    if(tracked_tracked && end<1024 && bottom<512 && x<=end && y<=bottom &&
       (x>=bounds_tracked.end || y>=bounds_tracked.bottom || end<bounds_tracked.x || bottom<bounds_tracked.y))return 1;
    return clean_live(revision,x,y,end,bottom);
}
#endif
static int unchanged_live(const X_live_Page *page,const X_gpu_TexPatch *p){
    if(!reusable_live(p))return 0;
    if(page->revision==revision_live)return 1;
#ifdef X_live_DIRTY_TILES
    unsigned d=(p->tpage>>7)&3,x=(p->tpage&15)*64,y=(p->tpage&16)*16;
    if(!source_tracked(page->revision,x+(p->u0>>(2-d)),y+p->v0,
                 x+(p->u1>>(2-d)),y+p->v1))return 0;
    if(d==2)return 1;
    unsigned cx=(p->clut&63)*16,cy=(p->clut>>6)&511;
    unsigned key=1u+p->clut+(d<<16),slot=(p->clut^(p->clut>>6))&15;
    if(tracked_tracked && clean_palette_tracked[slot]==key)return 1;
    if(!source_tracked(page->revision,cx,cy,cx+(d?255:15),cy))return 0;
    if(tracked_tracked)clean_palette_tracked[slot]=key;
    return 1;
#else
    return 0;
#endif
}
static unsigned bucket_live(unsigned tp,unsigned cl,unsigned u0,unsigned v0,unsigned u1,unsigned v1){
    unsigned key=tp|(cl<<16),bounds=u0|(v0<<8)|(u1<<16)|(v1<<24);
    return ((key*0x9e3779b1u)^(bounds*0x85ebca6bu))>>23;
}
/* Each parked GPU page already owns a disjoint set of padded rectangles.
 * Reuse those slots before rebuilding a layout. A slot is just space.
 * prepare_live independently verifies the source, CLUT, STP and revision
 * before skipping a write, including when the layout is identical. */
uint32_t retained_live,refilled_live,attempted_live;
unsigned budget_probes,space_probes,repacked_probes;
unsigned dense_wire,kept_wire[3];
static void height_order_live(const X_gpu_TexFrame *out,uint32_t *order,uint16_t *heights){
    unsigned base=0;
    for(unsigned i=256;i;i--){
        unsigned n=heights[i];
        heights[i]=(uint16_t)base;
        base+=n;
    }
    for(unsigned i=0;i<out->patches;i++)
        order[heights[patch_height(&out->patch[i])]++]=i;
}
static int retain_live(const X_live_Page *page,X_gpu_TexFrame *out,uint32_t *order,
                      const uint16_t *heads,const uint16_t *next,uint16_t *heights){
    static uint16_t owner[X_gpu_MAX_PATCHES],free_slots[X_gpu_MAX_PATCHES];
    static uint16_t px[X_gpu_MAX_PATCHES],py[X_gpu_MAX_PATCHES],ids[X_gpu_MAX_PATCHES],top[512];
    unsigned count=0,holes=0,height=0,budget=8192,filled=0;
    ++attempted_live;
    zero_audio(px,out->patches*sizeof *px);
    for(unsigned i=0;i<page->count;i++){
        const X_gpu_TexPatch *p=page->sorted+i;
        unsigned h=bucket_live(p->tpage,p->clut,p->u0,p->v0,p->u1,p->v1);
        owner[i]=0;
        for(unsigned link=heads[h];link;link=next[link-1]){
            unsigned id=link-1;
            if(px[id] || !match_patch(out->patch+id,p->tpage,p->clut,p->u0,p->v0,p->u1,p->v1))continue;
            px[id]=p->atlas_x;py[id]=p->atlas_y;
            owner[i]=link;
            break;
        }
        if(!owner[i])free_slots[holes++]=i;
    }
    /* Every old rectangle found one distinct, identical new key. The
     * page already proves disjoint placement. Publish directly in page
     * order and leave pixel validity to the per-patch revision check. */
    if(!holes && page->count==out->patches && !page->merged){
        for(unsigned i=0;i<page->count;i++){
            unsigned id=owner[i]-1;
            X_gpu_TexPatch *p=out->patch+id;
            p->atlas_x=px[id];p->atlas_y=py[id];p->valid=1;
            unsigned end=p->atlas_y+patch_height(p)+1;
            if(end>height)height=end;
            order[i]=id;
        }
        out->atlas_height=height;
        ++retained_live;
        return 2;
    }
    /* Merged candidates come with their own staged order. On an ordinary
     * miss the caller also needs height order if retention fails. */
    if(heights)height_order_live(out,order,heights);
    /* Reject unrelated pages cheaply (a level change or a split). */
    if(!page->count || (page->count-holes)*2<out->patches)return 0;
    /* Tallest first. Prefer an exact fit, otherwise the smallest padded
     * rectangle containing the new one. Consume each old slot at most once. */
    for(unsigned i=0;i<out->patches && holes;i++){
        unsigned id=order[i];
        if(px[id])continue;
        unsigned w=patch_width(out->patch+id),h=patch_height(out->patch+id);
        unsigned best=holes,area=~0u;
        for(unsigned j=0;j<holes;j++){
            if(!budget--){++budget_probes;goto repack;}
            const X_gpu_TexPatch *q=page->sorted+free_slots[j];
            unsigned qw=patch_width(q),qh=patch_height(q);
            if(qw<w || qh<h || qw*qh>=area)continue;
            best=j;area=qw*qh;
            if(w==qw && h==qh)break;
        }
        if(best==holes)continue;
        unsigned slot=free_slots[best];
        free_slots[best]=free_slots[--holes];
        owner[slot]=id+1;
        px[id]=page->sorted[slot].atlas_x;py[id]=page->sorted[slot].atlas_y;
        ++filled;
    }
    /* Old origins stay sorted. Only construct a skyline if a new patch
     * could not use an old slot. No output mutation until everything fits. */
    int grow=page->count-holes<out->patches;
    if(grow)zero_audio(top,sizeof top);
    for(unsigned i=0;i<page->count;i++){
        if(!owner[i])continue;
        unsigned id=owner[i]-1;
        const X_gpu_TexPatch *q=out->patch+id;
        unsigned end=px[id]+patch_width(q)+1,bottom=py[id]+patch_height(q)+1;
        if(!px[id] || !py[id] || end>512 || bottom>X_live_HEIGHT)return 0;
        if(grow)for(unsigned x=px[id]-1;x<end;x++)if(top[x]<bottom)top[x]=bottom;
        ids[count++]=id;
        if(height<bottom)height=bottom;
    }
    /* An entire run of equal column heights has one right edge.
     * Advance to the end of the highest run under each candidate. Until
     * that edge, sliding the patch right cannot lower its placement.
     * Keep the old small search for one or two additions. */
    static uint16_t edge[512];
    int runs=grow && out->patches-count>2;
    if(runs){
        unsigned end=512;
        for(unsigned x=512;x--;){
            if(x<511 && top[x]!=top[x+1])end=x+1;
            edge[x]=(uint16_t)end;
        }
    }
    if(grow)for(unsigned i=0;i<out->patches;i++){
        unsigned id=order[i];
        if(px[id])continue;
        const X_gpu_TexPatch *p=out->patch+id;
        unsigned w=patch_width(p)+2,h=patch_height(p)+2,left=0,best=X_live_HEIGHT+1-h;
        if(runs){
            for(unsigned x=0;x+w<=512 && best;){
                unsigned y=0,jump=edge[x];
                for(unsigned k=x;k<x+w;k=edge[k]){
                    if(!budget--){++budget_probes;goto repack;}
                    if(top[k]>=y){
                        y=top[k];jump=edge[k];
                        if(y>=best)break;
                    }
                }
                if(y<best){best=y;left=x;}
                x=jump;
            }
        }else for(unsigned x=0;x+w<=512 && best;){
            unsigned y=0,jump=x+1;
            for(unsigned k=x+w;k>x;){
                if(!budget--){++budget_probes;goto repack;}
                --k;
                if(top[k]>y){y=top[k];jump=k+1;if(y>=best)break;}
            }
            if(y<best){best=y;left=x;}
            x=jump;
        }
        if(best+h>X_live_HEIGHT){++space_probes;goto repack;}
        px[id]=left+1;py[id]=best+1;
        /* left is always a run boundary. Each interior column retains
         * its own valid right edge if the new right side splits a run. */
        for(unsigned x=left;x<left+w;x++){
            top[x]=best+h;
            if(runs)edge[x]=(uint16_t)(left+w);
        }
        if(height<best+h)height=best+h;
        unsigned j=count++;
        while(j && (py[ids[j-1]]>py[id] ||
              (py[ids[j-1]]==py[id] && px[ids[j-1]]>px[id]))){
            if(!budget--){++budget_probes;goto repack;}
            ids[j]=ids[j-1];--j;
        }
        ids[j]=id;
    }
    goto publish;
repack:
    /* Retention ran out of room or work. Keep a band of disjoint
     * placements and rebuild only its suffix. Use the original height
     * order, never the partially modified skyline. No pixels written
     * here. prepare_live still validates every source and palette. */
    if(!heights || page->count<96)return 0;
    /* Only pay for extra attempts when requested padded texels
     * cover at least three quarters of a page. Each attempt rebuilds
     * temporary placements from the untouched owner and height order. */
    unsigned area=0;
    for(unsigned j=0;j<out->patches;j++)
        area+=(patch_width(out->patch+j)+2)*(patch_height(out->patch+j)+2);
    unsigned dense=area>=3u*512*X_live_HEIGHT/4;
    dense_wire+=dense;
    for(unsigned attempt=0;attempt<(dense?3u:1u);attempt++){
        unsigned limit=(dense?3u-attempt:2u)*(X_live_HEIGHT/4);
        count=height=0;
        zero_audio(px,out->patches*sizeof *px);
        for(unsigned j=0;j<page->count;j++){
            const X_gpu_TexPatch *old=page->sorted+j;
            if(old->atlas_y>limit)break;
            if(!owner[j])continue;
            unsigned id=owner[j]-1;
            unsigned bottom=old->atlas_y+patch_height(out->patch+id)+1;
            if(bottom>limit)continue;
            px[id]=old->atlas_x;py[id]=old->atlas_y;
            if(height<bottom)height=bottom;
            ids[count++]=id;
        }
        if(!count)continue;
        unsigned x=0,y=height;
        for(unsigned j=0;j<out->patches;j++){
            unsigned id=order[j];
            if(px[id])continue;
            unsigned w=patch_width(out->patch+id)+2,h=patch_height(out->patch+id)+2;
            if(x+w>512){x=0;y=height;}
            if(y+h>X_live_HEIGHT)break;
            px[id]=x+1;py[id]=y+1;
            x+=w;
            if(y+h>height)height=y+h;
            ids[count++]=id;
        }
        if(count!=out->patches)continue;
        if(dense)++kept_wire[attempt];
        ++repacked_probes;
        goto publish;
    }
    return 0;
publish:
    if(count!=out->patches)return 0;
    for(unsigned i=0;i<count;i++){
        out->patch[i].atlas_x=px[i];out->patch[i].atlas_y=py[i];
        out->patch[i].valid=1;
        order[i]=ids[i];
    }
    out->atlas_height=height;
    ++retained_live;refilled_live+=filled;
    return 1;
}
