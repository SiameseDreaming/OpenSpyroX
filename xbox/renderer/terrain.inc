#ifdef X_live_SUBPIXEL

/* The direct traversal has already bounded the complete G3/G4/GT3/GT4
 * wire. Other layers still use the full model/sprite/portal handler. */
static __attribute__((noinline)) void capture_bench(unsigned index,unsigned addr,
        const uint8_t *wire,unsigned op){
    Precision_live *p=&precision_live;
    unsigned offset=addr-p->base;
    if(!p->ready || !p->base || offset>=262144 || (offset&3) ||
       p->ot[offset>>2]!=TERRAIN_live){
        precision_polygon_wire(index,addr,wire,op);
        freeze_world(index,wire,op,addr);
        return;
    }
    unsigned stride=(op&4)?3:2;
    unsigned a=pair_texture(p,xy_view(wire,1));
    unsigned b=pair_texture(p,xy_view(wire,1+stride));
    unsigned c=pair_texture(p,xy_view(wire,1+2*stride));
    unsigned d=(op&8)?pair_texture(p,xy_view(wire,1+3*stride)):0;
    uint16_t *z=p->packet_z[index];
    z[0]=a>>16;z[1]=b>>16;z[2]=c>>16;z[3]=d>>16;
    p->private_precision[index]=0;
    if(op==0x3c && (!z[0] || !z[1] || !z[2] || !z[3])){
        unsigned k=!z[0]?0:!z[1]?1:!z[2]?2:3;
        if(recover_frame(wire,z)){
            ++p->recovered_frame;
            p->private_precision[index]=k+1;
        }
    }
    uint16_t *dst=p->captured[index];
    dst[0]=(a&1023u)|(TERRAIN_live<<12);dst[1]=b&1023u;dst[2]=c&1023u;
    if(op&8)dst[3]=d&1023u;
    ++p->tagged;
    p->frozen+=!!(a&1023u)+!!(b&1023u)+!!(c&1023u)+!!(d&1023u);
}
#endif
