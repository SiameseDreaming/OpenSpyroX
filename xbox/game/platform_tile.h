#pragma once
/* The 4x4 interior of a Morton tile is four consecutive 2x2 blocks.
 * The rows have a 258-word pitch, so use unaligned transfers. The four
 * lanes are raw ARGB bits. No floating-point operations or GPU reads. */
static inline __attribute__((always_inline)) void tile_texture(uint32_t *dst,
        const uint32_t rows[4][258],unsigned x){
#if defined(__SSE__) && (defined(__clang__) || __GNUC__>=12)
    typedef float Four_texture __attribute__((vector_size(16)));
    for(unsigned j=0;j<4;j+=2){
        Four_texture a,b;
        __builtin_memcpy(&a,rows[j]+x,sizeof a);
        __builtin_memcpy(&b,rows[j+1]+x,sizeof b);
        Four_texture left=__builtin_shufflevector(a,b,0,1,4,5);
        Four_texture right=__builtin_shufflevector(a,b,2,3,6,7);
        __builtin_memcpy(dst+j*4,&left,sizeof left);
        __builtin_memcpy(dst+j*4+4,&right,sizeof right);
    }
#else
    for(unsigned k=0;k<4;k++){
        unsigned a=(k&1)*2,b=k&2;
        *dst++=rows[b][x+a]; *dst++=rows[b][x+a+1];
        *dst++=rows[b+1][x+a]; *dst++=rows[b+1][x+a+1];
    }
#endif
}

/* Separate the short unaligned edges from the hot, complete tile run.
 * At an aligned Y, the four row contributions are 0,2,8,10. */
static inline void rows_profile(uint32_t *dst,const uint32_t rows[4][258],
        const uint32_t *even,unsigned x0,unsigned y0,unsigned w,unsigned n){
    unsigned y=even[y0]<<1;
    if(n==4){
        unsigned x=0;
        while(x<w && ((x0+x)&3)){
            uint32_t *q=dst+(even[x0+x]|y);
            q[0]=rows[0][x];q[2]=rows[1][x];q[8]=rows[2][x];q[10]=rows[3][x];
            ++x;
        }
        for(;x+4<=w;x+=4)tile_texture(dst+(even[x0+x]|y),rows,x);
        for(;x<w;x++){
            uint32_t *q=dst+(even[x0+x]|y);
            q[0]=rows[0][x];q[2]=rows[1][x];q[8]=rows[2][x];q[10]=rows[3][x];
        }
        return;
    }
    /* Finish one write-combining line before touching the next.
     * Even partial tiles have consecutive horizontal pairs. */
    for(unsigned x=0;x<w;){
        unsigned col=x0+x;
        if((col&1) || x+1==w){
            for(unsigned j=0;j<n;j++)dst[even[col]|(even[y0+j]<<1)]=rows[j][x];
            ++x;
            continue;
        }
        unsigned step=(!(col&3) && x+4<=w)?4:2;
        uint32_t *base=dst+even[col];
        for(unsigned j=0;j<n;j++){
            uint32_t *q=base+(even[y0+j]<<1);
            __builtin_memcpy(q,rows[j]+x,8);
            if(step==4)__builtin_memcpy(q+4,rows[j]+x+2,8);
        }
        x+=step;
    }
}
