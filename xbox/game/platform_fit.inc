static inline void bounds_live(const uint32_t *r,unsigned n,uint8_t *u0,uint8_t *v0,uint8_t *u1,uint8_t *v1){
    unsigned lo=r[22]&255u,hi=lo,top=(r[22]>>8)&255u,bot=top;
    #pragma GCC unroll 3
    for(unsigned j=1;j<4;j++){
        if(j==3 && n==3)break;
        unsigned uv=uv_word(r,j),u=uv&255u,v=(uv>>8)&255u;
        if(u<lo)lo=u;
        if(u>hi)hi=u;
        if(v<top)top=v;
        if(v>bot)bot=v;
    }
    *u0=lo;*u1=hi;*v0=top;*v1=bot;
}
