#include "platform_tile.h"
#include "timing_gpu_profile.h"
extern volatile uint32_t x_wait_fast;
uint32_t x_wait_clear,x_wait_texels;
/* Parked UI only. Stage four rows in ordinary RAM. Emit each complete
 * Morton tile as 16 consecutive stores without reading the GPU page. */
static void x_wait_patch(const X_gpu_TexPatch *p,uint32_t *dst,X_gpu_TexFrame *out){
    static uint32_t rows[4][258],even[X_live_HEIGHT];
    uint32_t w=patch_width(p)+2,h=patch_height(p)+2;
    uint32_t x0=p->atlas_x-1u,y0=p->atlas_y-1u;
    if(((p->tpage>>7)&3u) || x0>=512 || y0>=X_live_HEIGHT || w>512-x0 || h>X_live_HEIGHT-y0){
        x_gte_patch(p,dst,out); return;
    }
    /* VRAM is immutable only for this parked build. Resolve collisions
     * by checking the full CLUT before using any decoded entries. */
    static uint32_t colors[16][16];
    int flame=flame_key_live(p->tpage,p->clut);
    unsigned slot=(p->clut^(p->clut>>6))&15u;
    uint32_t *pal=colors[slot];
    uint32_t tx=(p->tpage&15u)*64,ty=(p->tpage&16u)*16;
    if(!even[1]) for(uint32_t i=0;i<X_live_HEIGHT;i++) even[i]=offset_live(i);
    uint32_t key=p->clut|((uint32_t)p->stp<<16);
    if(keys16[slot]!=key){
        const uint16_t *palette=flame?ribbon_live.palette:texture_row_live((p->clut&63u)*16,(p->clut>>6)&511u,16);
        for(uint32_t i=0;i<16;i++)
            {
                uint16_t color=palette?palette[i]:(uint16_t)pixel_at((p->clut&63u)*16+i,(p->clut>>6)&511u);
                uint32_t rgb=rgb555(color);
                pal[i]=(p->stp && (color&0x8000u))?((rgb&0xffffffu)|0x80000000u):rgb;
            }
        keys16[slot]=key;
    }
    for(uint32_t y=0;y<h;){
        uint32_t n=4-((y0+y)&3);
        if(n>h-y)n=h-y;
        for(uint32_t j=0;j<n;j++){
            uint32_t v=ty+p->v0+(y+j?y+j-1:0);
            if(y+j==h-1)--v;
            uint32_t *r=rows[j],x=1;
            /* Reuse the previous staged row at a clamped edge. */
            if(j && (y+j==1 || y+j==h-1)){
                copy_audio(r,rows[j-1],w*sizeof *r);
                continue;
            }
            const uint16_t *src=flame?ribbon_live.rows[v]:texture_row_live(tx,v,(p->u1>>2)+1);
            if(src){
                unsigned u=p->u0;
                while(u<=p->u1 && (u&3)){
                    r[x++]=pal[(src[u>>2]>>((u&3)*4))&15];
                    ++u;
                }
                for(;u+3<=p->u1;u+=4){
                    unsigned packed=src[u>>2];
                    r[x++]=pal[(packed>>0)&15];
                    r[x++]=pal[(packed>>4)&15];
                    r[x++]=pal[(packed>>8)&15];
                    r[x++]=pal[(packed>>12)&15];
                }
                for(;u<=p->u1;u++)r[x++]=pal[(src[u>>2]>>((u&3)*4))&15];
            }else{
                for(uint32_t u=p->u0;u<=p->u1;){
                    uint32_t bits=pixel_at(tx+(u>>2),v)>>((u&3)*4);
                    do {r[x++]=pal[bits&15];bits>>=4;++u;} while((u&3) && u<=p->u1);
                }
            }
            r[0]=r[1];r[w-1]=r[w-2];
        }
        rows_profile(dst,rows,even,x0,y0+y,w,n);
        y+=n;
    }
    out->texels_decoded+=w*h;
    x_wait_texels+=w*h;
}
