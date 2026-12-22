/* GP0 3A has four RGB/XY pairs and uses the previously latched draw mode.
 * Reuse the flat quad coverage buffer, but keep its statistics separate. */
typedef struct {uint32_t mode,pixels;} G4Blend_live;
static void blend_g4151(void *arg,int32_t x,int32_t y,uint32_t rgb){
    G4Blend_live *b=arg;
    if((unsigned)x>=1024 || (unsigned)y>=512)return;
    unsigned pos=(unsigned)y*1024+(unsigned)x,bit=1u<<(pos&7);
    if(x_submit_coverage[pos>>3]&bit)return;
    x_submit_coverage[pos>>3]|=bit;
    ++b->pixels;
    x_live_g3_pixel(&b->mode,x,y,rgb);
}
static int draw_g4151(const uint32_t *w,const Xbox_state_GpuState *s,int replay){
    Xbox_triangle_G3 t[2];
    Xbox_triangle_Stats r[2];
    if(w[8]>3 || !x_surface_quad_preflight(w,s))return 0;
    for(unsigned i=0;i<2;i++)
        if(!x_live_decode_g3(w+i*2,&t[i]) || !x_backend_preflight_g3(&t[i],s,&r[i]))return 0;
    G4Blend_live b={w[8],0};
    /* Only rows reached by either triangle need their bits reset. */
    int lo=512,hi=-1;
    for(unsigned j=1;j<8;j+=2){
        int y=(int16_t)(w[j]>>16)+(int32_t)s->offset_y;
        if(y<lo)lo=y;
        if(y>hi)hi=y;
    }
    if(lo<(int)s->area_y0)lo=s->area_y0;
    if(hi>(int)s->area_y1)hi=s->area_y1;
    if(lo<=hi)__builtin_memset(x_submit_coverage+lo*128,0,(hi-lo+1)*128);
    for(unsigned i=0;i<2;i++){
        r[i]=xbox_triangle_raster_g3(&t[i],s->area_x0,s->area_y0,s->area_x1,s->area_y1,
            (int32_t)s->offset_x,(int32_t)s->offset_y,blend_g4151,&b);
        if(r[i].unsupported || (!r[i].accepted && !r[i].degenerate))return 0;
    }
    if(!replay)x_write_gpu.pixels+=b.pixels;
    return 1;
}
