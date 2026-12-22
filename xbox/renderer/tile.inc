// Expand 4-bit pages a word at a time. Stage each 32x32 Morton block in
// cacheable RAM so the final GPU upload is one contiguous 2 KiB copy.
static uint16_t pack_pause(unsigned p){
    return p?0x8000|((p&31)<<10)|(p&992)|((p>>10)&31):0;
}
static unsigned compactBlock_pause(uint16_t *dst,const uint32_t *r,unsigned *lastClut,uint16_t *pal){
    static uint16_t scratch[1024];
    static unsigned bits[32];
    if(!bits[1])for(unsigned j=0;j<32;j++)bits[j]=spread9(j);
    unsigned tp=r[1]>>16,cl=r[0]>>16,orient=tp>>12&7;
    unsigned fmt=tp>>7&3,px=r[0]&255,py=r[0]>>8&255,pixels=0;
    unsigned indexed=!fmt && !flame_key_live(tp,cl);
    uint16_t palette[16];
    if(indexed)for(unsigned i=0;i<16;i++)palette[i]=pack_pause(pixel_at((cl&63)*16+i,cl>>6&511));
    // Eight-bit water tiles use two indices per VRAM read. Decode the
    // palette once and precompute the two independent Morton offsets.
    if(fmt==1 && !flame_key_live(tp,cl)){
        uint16_t col[32],row[32];
        if(*lastClut!=cl){
            for(unsigned i=0;i<256;i++)pal[i]=pack_pause(pixel_at((cl&63)*16+i,cl>>6&511));
            *lastClut=cl;
        }
        for(unsigned i=0;i<32;i++){
            unsigned swap=(orient==1||orient==3||orient==4||orient==6);
            col[i]=bits[(orient==1||orient==2||orient==5||orient==6)?31-i:i]<<swap;
            row[i]=bits[(orient==2||orient==3||orient==6||orient==7)?31-i:i]<<(!swap);
        }
        for(unsigned y=0;y<32;y++){
            unsigned ty=((tp>>4)&1)*256+((py+y)&255),word=0;
            for(unsigned x=0;x<32;x++){
                unsigned sx=(px+x)&255;
                if(!x || !(sx&1))word=pixel_at((tp&15)*64+sx/2,ty);
                unsigned c=pal[(word>>((sx&1)*8))&255];
                scratch[row[y]|col[x]]=c;
                pixels+=!!c;
            }
        }
        memcpy(dst,scratch,sizeof scratch);
        return pixels;
    }
    for(unsigned y=0;y<32;y++){
        unsigned sy=(py+y)&255,packed=0;
        for(unsigned x=0;x<32;x++){
            unsigned sx=px+x,u=x,v=y;
            switch(orient){
                case 1:u=31-y;v=x;break;
                case 2:u=31-x;v=31-y;break;
                case 3:u=y;v=31-x;break;
                case 4:u=y;v=x;break;
                case 5:u=31-x;break;
                case 6:u=31-y;v=31-x;break;
                case 7:v=31-y;break;
            }
            unsigned c;
            if(indexed){
                if(!x || !(sx&3))packed=pixel_at((tp&15)*64+sx/4,((tp>>4)&1)*256+sy);
                c=palette[packed>>((sx&3)*4)&15];
            }else c=pack_pause(sample555(tp,cl,sx,sy,0));
            // Orientations 1 and 3 invert one another for source-to-destination.
            if(orient==1 || orient==3){u=31-u;v=31-v;}
            scratch[bits[u]|(bits[v]<<1)]=c;
            pixels+=!!c;
        }
    }
    memcpy(dst,scratch,sizeof scratch);
    return pixels;
}
