extern volatile uint32_t x_gte_fast;
/* UI only, while parked. Rebuild each 4-bit palette from this frame's VRAM. */
static void x_gte_patch(const X_gpu_TexPatch *p,uint32_t *dst,X_gpu_TexFrame *out){
    static uint32_t even[X_live_HEIGHT];
    uint32_t palette[16],i,y,x,w=patch_width(p),h=patch_height(p);
    uint32_t four=((p->tpage>>7)&3u)==0,tx=(p->tpage&15u)*64,ty=(p->tpage&16u)*16;
    if(!even[1]) for(i=0;i<X_live_HEIGHT;i++) even[i]=offset_live(i);
    if(four) for(i=0;i<16;i++)
        palette[i]=rgb555((uint16_t)pixel_at((p->clut&63u)*16+i,(p->clut>>6)&511u));
    for(y=0;y<h+2;y++){
        uint32_t yy=p->atlas_y+y-1,v=p->v0+(y?(y>h?h:y)-1:0);
        uint32_t last=256,word=0;
        if(yy>=X_live_HEIGHT) continue;
        for(x=0;x<w+2;x++){
            uint32_t xx=p->atlas_x+x-1,u=p->u0+(x?(x>w?w:x)-1:0),color;
            if(xx>=X_gpu_ATLAS_DIM) continue;
            if(four){
                if(last!=u/4){ last=u/4; word=pixel_at(tx+last,ty+v); }
                color=palette[(word>>((u&3)*4))&15];
            }else color=decode_texel(p->tpage,p->clut,u,v);
            dst[even[xx]|(even[yy]<<1)]=color;
            ++out->texels_decoded;
        }
    }
}
