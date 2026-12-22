#include "platform_tile.h"
#include "timing_gpu_profile.h"
extern volatile uint32_t x_textured_fast;
uint32_t x_textured_texels;
/* Parked UI only. Stage four rows in ordinary RAM. Emit each complete
 * Morton tile as 16 consecutive stores without reading the GPU page. */
static void x_textured_patch(const X_gpu_TexPatch *p,uint32_t *dst,X_gpu_TexFrame *out){
    static uint32_t rows[4][258],even[X_live_HEIGHT];
    uint32_t w=patch_width(p)+2,h=patch_height(p)+2;
    uint32_t x0=p->atlas_x-1u,y0=p->atlas_y-1u;
    unsigned direct=((p->tpage>>7)&3u)==2u;
    if((!direct && ((p->tpage>>7)&3u)!=1u) || x0>=512 || y0>=X_live_HEIGHT || w>512-x0 || h>X_live_HEIGHT-y0){
        x_gte_patch(p,dst,out); return;
    }
    /* VRAM is immutable only for this parked build. Resolve collisions
     * by checking the full CLUT before using any decoded entries. */
    static uint32_t colors[4][256];
    unsigned slot=(p->clut^(p->clut>>6))&3u;
    uint32_t *pal=colors[slot];
    uint32_t tx=(p->tpage&15u)*64,ty=(p->tpage&16u)*16;
    if(!even[1]) for(uint32_t i=0;i<X_live_HEIGHT;i++) even[i]=offset_live(i);
    uint32_t key=p->clut|((uint32_t)p->stp<<16);
    if(!direct && keys_tracked[slot]!=key){
        const uint16_t *palette=texture_row_live((p->clut&63u)*16,(p->clut>>6)&511u,256);
        for(uint32_t i=0;i<256;i++)
            {
                uint16_t color=palette?palette[i]:(uint16_t)pixel_at((p->clut&63u)*16+i,(p->clut>>6)&511u);
                uint32_t rgb=rgb555(color);
                pal[i]=(p->stp && (color&0x8000u))?((rgb&0xffffffu)|0x80000000u):rgb;
            }
        keys_tracked[slot]=key;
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
            if(direct){
                /* Stage direct RGB555 alongside indexed rows. Preserve the
                 * scalar sampler's STP-only wrap at the right VRAM edge. */
                unsigned start=tx+p->u0;
                const uint16_t *line=start<=1024-(w-2)?texture_row_live(start,v,w-2):NULL;
                for(unsigned k=0;k<w-2;k++){
                    uint16_t color=line?line[k]:pixel_at((start+k)&(p->stp?1023u:~0u),v);
                    uint32_t rgb=rgb555(color);
                    r[k+1]=(p->stp && (color&0x8000u))?((rgb&0xffffffu)|0x80000000u):rgb;
                }
                r[0]=r[1];r[w-1]=r[w-2];
                continue;
            }
            const uint16_t *src=texture_row_live(tx,v,(p->u1>>1)+1);
            if(src){
                /* Little-endian VRAM stores two consecutive indices per
                 * word. Byte loads also handle odd origins and widths. */
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
                const unsigned char *indices=(const unsigned char *)src+p->u0;
                #pragma GCC unroll 4
                for(unsigned k=0;k<w-2;k++)r[k+1]=pal[indices[k]];
#else
                unsigned u=p->u0;
                while(u<=p->u1 && (u&1)){
                    r[x++]=pal[(src[u>>1]>>((u&1)*8))&255];
                    ++u;
                }
                for(;u+1<=p->u1;u+=2){
                    unsigned packed=src[u>>1];
                    r[x++]=pal[(packed>>0)&255];
                    r[x++]=pal[(packed>>8)&255];
                }
                for(;u<=p->u1;u++)r[x++]=pal[(src[u>>1]>>((u&1)*8))&255];
#endif
            }else{
                for(uint32_t u=p->u0;u<=p->u1;){
                    uint32_t bits=pixel_at((tx+(u>>1))&(p->stp?1023u:~0u),v)>>((u&1)*8);
                    do {r[x++]=pal[bits&255];bits>>=8;++u;} while((u&1) && u<=p->u1);
                }
            }
            r[0]=r[1];r[w-1]=r[w-2];
        }
        rows_profile(dst,rows,even,x0,y0+y,w,n);
        y+=n;
    }
    out->texels_decoded+=w*h;
    if(!direct)x_textured_texels+=w*h;
}
