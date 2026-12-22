#pragma once
#include "precision_precision.h"
/* The third coordinate is Q-1. Plain vertices have zero here, so the
 * 3-component NV2A attribute's implicit W=1 leaves them unchanged.
 * A single constant scale keeps shared endpoints identical. Interpolating
 * U*Q, V*Q and Q-1 through clipping commutes with adding 1 in tex_vs. */
static inline int factors_audio(unsigned index,unsigned n,float factor[4]){
    Precision_live *p=&precision_live;
    if(index>=PRECISION_SLOTS_live || (n!=3 && n!=4) || !terrain_packet_live(index))return 0;
    const uint16_t *z=p->packet_z[index];
    unsigned lo=z[0],hi=z[0];
    ++p->eligible_audio;
    for(unsigned j=1;j<n;j++){
        if(z[j]<lo)lo=z[j];
        if(z[j]>hi)hi=z[j];
    }
    if(!lo || hi==65535){++p->missing_audio;return 0;}
    /* A single bad match on an extreme depth discontinuity can pull
     * a whole polygon across its texture. Reject the entire primitive. */
    if(hi>4u*lo){++p->guard_audio;return 0;}
    if(lo==hi){++p->flat_audio;return 0;}
#if defined(__SSE__) && (defined(__GNUC__) || defined(__clang__))
    /* Exact packed SSE1 division, including on the Xbox CPU. Duplicate
     * the first corner in the unused lane for a triangle. */
    typedef float Float4 __attribute__((vector_size(16)));
    Float4 depths={(float)z[0],(float)z[1],(float)z[2],(float)(n==4?z[3]:z[0])};
    Float4 q=(Float4){4096.f,4096.f,4096.f,4096.f}/depths;
    __builtin_memcpy(factor,&q,sizeof q);
#else
    for(unsigned j=0;j<n;j++)factor[j]=4096.f/(float)z[j];
#endif
    ++p->corrected_audio;
    return 1;
}
