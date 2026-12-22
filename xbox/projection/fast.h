#pragma once
#include "host-build/geometry.inc"
/* The common world transform is a rotation without translation. Reject
 * before any stores if the fast arithmetic cannot represent every flag.
 * The generic kernel retains the original partial sums and saturation. */
static __attribute__((noinline)) unsigned generic_project(uint8_t *p,const uint8_t *rom,
        unsigned scale,const uint16_t *ratios){
    return geometry_geometry(p,rom,1572865u,0,scale,ratios);
}
static inline __attribute__((always_inline)) unsigned project_project(uint8_t *p,const uint8_t *rom,
        unsigned scale,const uint16_t *ratios){
    if(!ratios || (s32g_live(p+116)|s32g_live(p+120)|s32g_live(p+124)|s32g_live(p+204)) ||
       s32g_live(p+200)!=(256<<16|341) || s32g_live(p+192)!=256 || s32g_live(p+196)!=120 ||
       precision_live.producer)goto slow;
    /* Signed 16-bit inputs and [-16384,16383] coefficients put the
     * three-term dot inside int32 even for an input of -32768. */
    unsigned mask=0;
    for(unsigned i=0;i<9;i++)mask|=(unsigned)(s16g_live(p+96+i*2)+16384);
    if(mask>=32768)goto slow;
    int a=s16g_live(p),b=s16g_live(p+2),c=s16g_live(p+4),v[3];
    for(unsigned j=0;j<3;j++){
        const uint8_t *m=p+96+6*j;
        v[j]=(s16g_live(m)*a+s16g_live(m+2)*b+s16g_live(m+4)*c)>>12;
    }
    unsigned z=v[2];
    if(z-MIN_Z_live>=LIMIT_Z_live-MIN_Z_live || z>32767 ||
       ((unsigned)(v[0]+32768)|(unsigned)(v[1]+32768))>65535)goto slow;
    unsigned q=ratios[z-MIN_Z_live];
    if(!q)goto slow;
    int fx=(int)q*v[0],fy=(int)q*v[1];
    int x=256+(fx>>16),y=120+(fy>>16);
    if(((unsigned)(x+1024)|(unsigned)(y+1024))>=2048)goto slow;
    unsigned xy=(uint16_t)x|((unsigned)y<<16);
    put32g_live(p+38,s32g_live(p+42));put32g_live(p+42,s32g_live(p+46));
    put32g_live(p+54,s32g_live(p+56));put16g_live(p+58,s16g_live(p+60));
    put32g_live(p+46,xy);put32g_live(p+50,xy);put16g_live(p+60,z);
    for(unsigned j=0;j<3;j++){
        put32g_live(p+68+j*4,v[j]);put16g_live(p+32+j*2,v[j]);
    }
    put32g_live(p+64,q<<8);put16g_live(p+30,q>>4);put32g_live(p+212,0);
    if(scale!=2 && precision_live.collect){
        remember_z_audio(xy,fx,fy,scale?z>>4:z);
        ++precision_live.extra_sync;
    }
    return q;
slow:
    return generic_project(p,rom,scale,ratios);
}
/* In-range colour channels interpolated with a 12-bit fractional weight
 * stay in [0,4095], so neither clamp can fire. */
static inline void shade_project(uint8_t *p){
    unsigned w=(uint16_t)s16g_live(p+30);
    int a=s32g_live(p+180),b=s32g_live(p+184),c=s32g_live(p+188);
    if(w>4096 || (unsigned)(a|b|c)>4095){bound_shade_live(p,7864336u,0);return;}
    int target_project[3]={a,b,c};
    unsigned rgb=(unsigned)p[27]<<24;
    for(unsigned j=0;j<3;j++){
        unsigned m=(p[24+j]*16u*(4096-w)+w*target_project[j])>>12;
        put32g_live(p+68+4*j,m);put16g_live(p+32+2*j,m);
        rgb|=(m>>4)<<(8*j);
    }
    put32g_live(p+80,s32g_live(p+84));put32g_live(p+84,s32g_live(p+88));
    put32g_live(p+88,rgb);put32g_live(p+212,0);
}
