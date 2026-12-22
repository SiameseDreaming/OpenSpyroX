static int activeSky_travel(Mesh_terrain *m,const uint8_t *ram){
    const uint32_t *sky=span_terrain(ram,0x80078a40,5);
    m->tint=sky[4];
    if(!sky[0]){m->skyEnd=m->count;return 1;}
    if(sky[0]>256)return 0;
    const uint32_t *list=span_terrain(ram,sky[1],sky[0]);
    if(!list)return 0;
    m->skyEnd=m->count;
    for(unsigned i=0;i<sky[0];i++){
        const uint32_t *h=span_terrain(ram,list[i],6);
        if(!h)return 0;
        unsigned nv=h[3]&65535,nc=h[4]>>16,nf=h[4]&65535;
        if(!span_terrain(ram,list[i],6+nv+nc+2*nf)||m->skyEnd+3*nf>Max_terrain)return 0;
        const uint32_t *xyz=h+6,*rgb=xyz+nv,*f=rgb+nc;
        for(unsigned j=0;j<nf;j++,f+=2)for(int shift=22;shift>=2;shift-=10){
            unsigned vi=f[0]>>shift&255,ci=f[1]>>shift&255;
            if(vi>=nv||ci>=nc)return 0;
            unsigned p=xyz[vi],c=rgb[ci];
            int x=(int16_t)(h[3]>>16)+(int)(p>>21);
            int y=-(int16_t)h[2]+(int)(p>>10&2047);
            int z=-(int16_t)(h[2]>>16)+(int)(p&1023);
            m->v[m->skyEnd++]=(Cached_sky){{64*x,64*y,64*z},c,0,0};
        }
    }
    return 1;
}

