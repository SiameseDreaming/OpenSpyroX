/* On replay only, the two validated triangles of a flat rectangle
 * cover every pixel centre in [left,right) x [top,bottom) exactly once
 * after shared-edge suppression. Other topology uses the rasterizer. */
static int rectangle_live(const Xbox_triangle_G3 *a,const Xbox_triangle_G3 *b,const Xbox_state_GpuState *st){
    const Xbox_triangle_Vertex *v=a->v,*end=&b->v[2];
    Xbox_triangle_Stats ra,rb;
    if(!((v[0].x==v[1].x && v[0].y==v[2].y && end->x==v[2].x && end->y==v[1].y) ||
         (v[0].y==v[1].y && v[0].x==v[2].x && end->y==v[2].y && end->x==v[1].x)) ||
       st->area_x1>=512 || shot_live.n || x_live.pending ||
       !x_backend_preflight_g3(a,st,&ra) || !x_backend_preflight_g3(b,st,&rb) ||
       !ra.accepted || !rb.accepted)return 0;
    int x0=v[0].x+(int32_t)st->offset_x,y0=v[0].y+(int32_t)st->offset_y;
    int x1=end->x+(int32_t)st->offset_x,y1=end->y+(int32_t)st->offset_y;
    if(x0>x1){int tmp=x0;x0=x1;x1=tmp;}
    if(y0>y1){int tmp=y0;y0=y1;y1=tmp;}
    if(x0<(int)st->area_x0)x0=st->area_x0;
    if(y0<(int)st->area_y0)y0=st->area_y0;
    if(x1>(int)st->area_x1+1)x1=st->area_x1+1;
    if(y1>(int)st->area_y1+1)y1=st->area_y1+1;
    if(x0>=x1 || y0>=y1)return 1;
#ifdef X_live_DIRECT_TEXTURES
    extern uint16_t *blend_span_live(unsigned,unsigned,unsigned,unsigned);
    uint16_t *base=blend_span_live(x0,y0,x1-x0,y1-y0);
    if(!base)return 0;
#endif
    ++x_live.rectangles;
    uint16_t fg=(v->r>>3)|((v->g>>3)<<5)|((v->b>>3)<<10);
    uint16_t red[32],green[32],blue[32];
    for(unsigned i=0;i<32;i++){
        red[i]=x_submit_blend5(i,fg&31,x_submit_abr);
        green[i]=x_submit_blend5(i,(fg>>5)&31,x_submit_abr)<<5;
        blue[i]=x_submit_blend5(i,fg>>10,x_submit_abr)<<10;
    }
    uint16_t bg=0,out=0;
    for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++){
#ifdef X_live_DIRECT_TEXTURES
        uint16_t *dest=base+(y-y0)*1024+(x-x0);
        bg=*dest;
#else
        bg=xbox_vram_pixel(x,y);
#endif
        out=red[bg&31]|green[(bg>>5)&31]|blue[(bg>>10)&31];
#ifdef X_live_DIRECT_TEXTURES
        *dest=out;
#else
        xbox_texture_vram_write555(x,y,out);
#endif
    }
    x_submit_last_bg=bg;x_submit_last_fg=fg;x_submit_last_out=out;
    if(!x_write_gpu.wrote_pixels){x_write_gpu.first_x=x0;x_write_gpu.first_y=y0;}
    x_write_gpu.last_x=x1-1;x_write_gpu.last_y=y1-1;
    x_write_gpu.last_rgb555=out;x_write_gpu.wrote_pixels=1;
    x_submit_pixels+=(x1-x0)*(y1-y0);
    return 1;
}
