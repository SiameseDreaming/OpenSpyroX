/* Called on validated LoadImage rectangles, never on the packet hot path.
 * Deferred writes are confined to the left half. For uploads on the right
 * half, bound the (non-wrapping) page samples and the entire palette. */
static int uses_live(const X_live_Draw *p,unsigned x,unsigned y,unsigned w,unsigned h){
    unsigned op=p->words[0]>>24,n;
    switch(op){
    case 0x40:case 0x50:case 0x32:case 0x3a:case 0x2a:return 0;
    case 0x34:case 0x36:n=3;break;
    case 0x3c:case 0x3e:n=4;break;
    default:return 1;
    }
    const Xbox_state_GpuState st={.offset_x=p->ox,.offset_y=p->oy};
    X_texture_Tex t;
    if(!validate_tex_live(p->words,&st,&t,n) || t.page_x<512 ||
       t.page_x+(64u<<t.depth)>1024)return 1;
    sample_state_live(p->words,&t);
    if(t.flame)return 0; /* private, immutable and outside the uploaded VRAM */
    if(t.depth<2 && y<=t.clut_y && y+h>t.clut_y &&
       x<t.clut_x+(t.depth?256:16) && x+w>t.clut_x)return 1;
    /* Once the palette is clear, a disjoint complete page proves that
     * none of the packet's unsigned 8-bit UVs can reach the upload. */
    if(x>=t.page_x+(64u<<t.depth) || x+w<=t.page_x ||
       y>=t.page_y+256 || y+h<=t.page_y)return 0;
    /* Nonnegative barycentric weights sum to the denominator. Rounding to
     * nearest cannot leave the inclusive range of the original integer UVs. */
    unsigned u0=255,u1=0,v0=255,v1=0;
    for(unsigned i=0;i<n;i++){
        unsigned uv=p->words[3*i+2],u=uv&255,v=(uv>>8)&255;
        if(u<u0)u0=u;
        if(u>u1)u1=u;
        if(v<v0)v0=v;
        if(v>v1)v1=v;
    }
    unsigned shift=2-t.depth;
    return x<=t.page_x+(u1>>shift) && x+w>t.page_x+(u0>>shift) &&
           y<=t.page_y+v1 && y+h>t.page_y+v0;
}

/* A single immutable copy may belong to a parked pause page OR to the
 * live queue prefix preceding an overwrite. Later commands see live VRAM.
 * A second conflicting version forces the original ordered drain. */
int before_upload_live(unsigned x,unsigned y,unsigned w,unsigned h){
    if(!x_live.pending)return 0;
    if(x_live_enabled==2 && x>=512 && x<1024 && y<512 && w<=1024-x && h<=512-y){
        int fits=x+w<=768 && y+h<=225;
        unsigned i=fits?x_live.prefix:0;
        for(;i<x_live.pending;i++)if(uses_live(entry_atlas(i),x,y,w,h))break;
        if(i==x_live.pending){++x_live.independent;return 0;}
        if(fits && !shot_live.n && !x_live.prefix){
            x_live.prefix=x_live.pending;
            ++x_live.saved_uploads;
            x_live.saved_commands+=x_live.pending;
            return 1;
        }
    }
    ++x_live.transfers;
    x_live_drain();
    return 0;
}
