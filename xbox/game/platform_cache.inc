/* UI only. Each page owns its previous packed layout, never a copy of the
 * write-combined pixels. Reuse requires unchanged sources AND placement. */
typedef struct {
    uint32_t *dst;
    uint64_t revision;
    unsigned count,live,merged;
    X_gpu_TexPatch sorted[X_gpu_MAX_PATCHES];
} X_live_Page;
static X_live_Page cache_live[2],*next_live;
uint32_t x_live_hits,x_live_saved;
static uint64_t revision_live;
void x_live_cache_page(unsigned page,uint64_t revision){
    next_live=page<2?&cache_live[page]:NULL;
    revision_live=revision;
}
static int reusable_live(const X_gpu_TexPatch *p){
    unsigned depth=(p->tpage>>7)&3,tx=(p->tpage&15)*64;
    return depth<3 && tx>=512 && tx+(64u<<depth)<=1024 &&
           (depth==2 || (p->clut&63)>=32);
}
static unsigned location_live(const X_gpu_TexPatch *p){
    return p->atlas_y*512u+p->atlas_x;
}
#include "platform_retain.inc"
static void prepare_live(X_live_Page *page,uint32_t *dst,X_gpu_TexFrame *out,
                       uint32_t *order,unsigned used,uint8_t *hit,int live){
    x_live_hits=x_live_saved=0;
    if(!page){
        /* An uncached build may overwrite either allocation. */
        cache_live[0].dst=cache_live[1].dst=NULL;
    }
    if(!page || page->dst!=dst || !current_live_page(page) || (!live && page->live)){
        /* Untracked writes invalidate every hit. On an existing live
         * allocation the misses refill all sampled interiors and gutters.
         * First use and diagnostic reads still require a white background. */
        if(!live || !page || page->dst!=dst)
            for(unsigned i=0;i<512*X_live_HEIGHT;i++)dst[i]=0xffffffffu;
    }else{
        /* Both lists are in increasing shelf order. Restore white outside
         * the new layout before filling any misses, including moved borders. */
        unsigned j=0;
        for(unsigned i=0;i<page->count;i++){
            const X_gpu_TexPatch *old=&page->sorted[i];
            unsigned pos=location_live(old);
            while(j<used && location_live(&out->patch[order[j]])<pos)++j;
            if(j<used){
                const X_gpu_TexPatch *p=&out->patch[order[j]];
                /* A larger replacement at the same origin overwrites
                 * every old texel, including its one-pixel border. */
                if(location_live(p)==pos && patch_width(p)>=patch_width(old) &&
                   patch_height(p)>=patch_height(old)){
                    if(old->stp==p->stp && match_patch(old,p->tpage,p->clut,p->u0,p->v0,p->u1,p->v1) && unchanged_live(page,p))
                        hit[order[j]]=1;
                    continue; /* same footprint, fully rewritten on a miss */
                }
            }
            /* Live UVs are bounded to current patches. Misses rewrite every pixel and gutter. */
            if(live)continue;
            static uint32_t even[X_live_HEIGHT];
            if(!even[1])for(unsigned x=0;x<X_live_HEIGHT;x++)even[x]=offset_live(x);
            /* An aligned 4x4 Morton tile is exactly one contiguous
             * 64-byte write. Keep scalar stores on the four fringes. */
            unsigned left=old->atlas_x-1,right=old->atlas_x+patch_width(old)+1;
            unsigned end=old->atlas_y+patch_height(old)+1;
            for(unsigned y=old->atlas_y-1;y<end;){
                unsigned rows=(!(y&3u) && y+4<=end)?4:1;
                unsigned x=left;
                while(x<right){
                    if(rows==4 && !(x&3u) && x+4<=right){
                        memset(dst+(even[x]|(even[y]<<1)),255,64);
                        x+=4;
                    }else{
                        for(unsigned k=0;k<rows;k++)dst[even[x]|(even[y+k]<<1)]=0xffffffffu;
                        ++x;
                    }
                }
                y+=rows;
            }
        }
    }
    if(page){
        page->dst=dst;page->revision=revision_live;page->count=used;page->live=live;
        page->merged=x_live_skyline==3 || x_live_skyline==4;
        for(unsigned i=0;i<used;i++)page->sorted[i]=out->patch[order[i]];
    }
}
