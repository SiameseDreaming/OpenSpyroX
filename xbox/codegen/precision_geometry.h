#pragma once
#include "native_spans.h"
#ifdef X_live_SUBPIXEL
#include "precision_precision.h"
#endif
/* PsyZ libgte RTP_VERTEX, RTP_DEPTH and NCLIP semantics. The guest
 * structure is little-endian and several FIFO words are unaligned. */
static inline int16_t s16g_live(const uint8_t *p){
    int16_t x; __builtin_memcpy(&x,p,2); return x;
}
static inline int32_t s32g_live(const uint8_t *p){
    int32_t x; __builtin_memcpy(&x,p,4); return x;
}
static inline void put16g_live(uint8_t *p,uint16_t x){__builtin_memcpy(p,&x,2);}
static inline void put32g_live(uint8_t *p,uint32_t x){__builtin_memcpy(p,&x,4);}
static inline int satg_live(int x,int lo,int hi,unsigned bit,unsigned *f){
    if(x<lo || x>hi){*f|=bit;return x<lo?lo:hi;}
    return x;
}
static inline unsigned ovg216(int64_t x){
    return x>2147483647?65536u:x< -2147483648LL?32768u:0u;
}
/* Exact PsyZ reciprocal, including the saturation threshold. */
static inline __attribute__((always_inline)) unsigned divide_live(const uint8_t *table,unsigned h,unsigned sz,unsigned *f){
    if(h>=2*sz){*f|=1u<<17;return 131071;}
    unsigned shift=__builtin_clz(sz)-16,d=sz<<shift,u=table[(d-32704)>>7]+257u;
    d=(33554560u-d*u)>>8;
    d=(128u+d*u)>>8;
    uint64_t r=((uint64_t)(h<<shift)*d+32768)>>16;
    return r<131071?(unsigned)r:131071;
}
/* Call only after validating the full register block and divide table. */
static inline __attribute__((always_inline)) unsigned bound_geometry_live(uint8_t *p,const uint8_t *table,unsigned cmd,unsigned kind){
    unsigned f=0,div=0;
    if(kind==2){
        int a=s16g_live(p+40),b=s16g_live(p+44),c=s16g_live(p+48);
        /* Each 16-bit coordinate times a signed difference fits in
         * int32. The two sums must both set the original MAC0 flags.
         * If the first overflows the third term cannot take the exact
         * sum past the opposite limit. Keep its flag and wrap the low word. */
        int x=s16g_live(p+38)*(b-c),y=s16g_live(p+42)*(c-a),z=s16g_live(p+46)*(a-b);
        int partial,n;
        if(__builtin_add_overflow(x,y,&partial)){
            f=x<0?32768u:65536u;
            n=(int32_t)((uint32_t)partial+(uint32_t)z);
        }else if(__builtin_add_overflow(partial,z,&n)){
            f=z<0?32768u:65536u;
        }
        put32g_live(p+64,n);
    }else{
        if(!kind){
            put32g_live(p+38,s32g_live(p+42));
            put32g_live(p+42,s32g_live(p+46));
            put32g_live(p+54,s32g_live(p+56));
            put16g_live(p+58,s16g_live(p+60));
        }else put16g_live(p+54,s16g_live(p+60));
        for(int i=kind?0:2;i<3;i++){
            const uint8_t *v=p+(kind?8*i:0);
            int ir[3],z=0;
            /* Fixed three-row transform. Keep the exact signed accumulator and FIFO order. */
            #pragma GCC unroll 3
            for(int j=0;j<3;j++){
                const uint8_t *m=p+96+6*j;
                /* Translation is an exact multiple of 4096. After the shift,
                 * the three 16-bit products fit in 21 signed bits. A signed
                 * add overflow is exactly the original 44-bit range test. */
                int32_t tr=s32g_live(p+116+j*4);
                int64_t dot=(int64_t)s16g_live(m)*s16g_live(v)+
                    s16g_live(m+2)*s16g_live(v+2)+s16g_live(m+4)*s16g_live(v+4);
                if(__builtin_add_overflow(tr,(int32_t)(dot>>12),&z))
                    f|=(tr<0?1u<<27:1u<<30)>>j;
                int mac=(cmd&524288)?z:(int32_t)(((uint32_t)tr<<12)+(uint32_t)dot);
                ir[j]=satg_live(mac,(cmd&1024)?0:-32768,32767,j==2?0:1u<<(24-j),&f);
                if(i==2){
                    put32g_live(p+68+4*j,mac);
                    put16g_live(p+32+2*j,ir[j]);
                }
            }
            if(z< -32768 || z>32767)f|=1u<<22;
            unsigned sz=satg_live(z,0,65535,1u<<18,&f),h=(uint16_t)s16g_live(p+200);
            put16g_live(p+56+2*i,sz);
            div=divide_live(table,h,sz,&f);
            for(int j=0;j<2;j++){
                int x=(int32_t)((unsigned)s32g_live(p+192+4*j)+(unsigned)(((int64_t)div*ir[j])>>16));
                if(x< -32768 || x>32767)f|=x<0?32768:65536;
                put16g_live(p+38+i*4+j*2,satg_live(x,-1024,1023,16384u>>j,&f));
            }
        }
#ifdef X_live_SUBPIXEL
        if(!kind && precision_live.producer && div<131071 && (uint16_t)s16g_live(p+60)<65535)
            model_point_live((unsigned)s32g_live(p+46),div*(unsigned)s16g_live(p+32),div*(unsigned)s16g_live(p+34));
#endif
        put32g_live(p+50,s32g_live(p+46));
        int64_t dq=(int64_t)div*s16g_live(p+202)+s32g_live(p+204);
        f|=ovg216(dq);
        if(dq<0 || dq>16777216)f|=4096;
        put32g_live(p+64,dq);
        put16g_live(p+30,satg_live(dq>>12,0,4096,0,&f));
    }
    put32g_live(p+212,f|((f&0x7f87e000u)?0x80000000u:0));
    return div;
}
static inline int geometry216(uint32_t base,unsigned cmd,unsigned kind){
    uint8_t *p=span_live(base,78496,216);
    if(!p || kind>2)return 0;
    const uint8_t *table=kind==2?NULL:span_live(base,4976,257);
    if(kind!=2 && !table)return 0;
    bound_geometry_live(p,table,cmd,kind);
    return 1;
}

/* PsyZ DPCS and INTPL differ only in the initial colour source.
 * Keep signed 44-bit overflow, both saturation stages and FIFO ordering. */
static inline __attribute__((always_inline)) void bound_shade_live(uint8_t *p,unsigned cmd,unsigned op){
    unsigned flags=0;
    if(op==2){
        unsigned sum=(uint16_t)s16g_live(p+56)+(uint16_t)s16g_live(p+58)+(uint16_t)s16g_live(p+60);
        int32_t mac=(int32_t)(sum*(uint32_t)s16g_live(p+208));
        put32g_live(p+64,mac);
        put16g_live(p+28,satg_live(mac>>12,0,65535,1u<<18,&flags));
    }else{
        unsigned shift=(cmd&524288)?12:0;
        unsigned rgb=(unsigned)p[27]<<24;
        int ir0=s16g_live(p+30);
        #pragma GCC unroll 3
        for(unsigned j=0;j<3;j++){
            unsigned bit=1u<<(24-j);
            int src=op?s16g_live(p+32+2*j):p[24+j]*16;
            int far_colour=s32g_live(p+180+4*j),diff;
            /* Both operands are multiples of 4096. Subtract in shifted
             * units. The signed overflow flag is exactly the 44-bit flag,
             * and SF=0 needs only the low 32 bits of the restored value. */
            if(__builtin_sub_overflow(far_colour,src,&diff))
                flags|=(far_colour<0?1u<<27:1u<<30)>>j;
            if(!shift)diff=(int32_t)((uint32_t)diff<<12);
            int delta=satg_live(diff,-32768,32767,bit,&flags);
            int mac=(src*4096+ir0*delta)>>shift;
            put32g_live(p+68+j*4,mac);
            put16g_live(p+32+j*2,satg_live(mac,(cmd&1024)?0:-32768,32767,bit,&flags));
            rgb|=(unsigned)satg_live(mac>>4,0,255,1u<<(21-j),&flags)<<(8*j);
        }
        put32g_live(p+80,s32g_live(p+84));
        put32g_live(p+84,s32g_live(p+88));
        put32g_live(p+88,rgb);
    }
    put32g_live(p+212,flags|((flags&0x7f87e000u)?0x80000000u:0));
}
static inline int shade216(uint32_t base,unsigned cmd,unsigned op){
    uint8_t *p=span_live(base,78496,216);
    if(!p || op>2)return 0;
    bound_shade_live(p,cmd,op);
    return 1;
}

/* Only fixed PsyZ rotation, light and colour matrix slots. Stack matrices,
 * wider operands and noncanonical backing keep the translated routine. */
static inline int matrix216(uint32_t base,unsigned sf,unsigned lm,uint32_t matrix,
                            int32_t x,int32_t y,int32_t z,int32_t a,int32_t b,int32_t c){
    uint32_t off=matrix-(SPYRO_MODULE_BASE+78496u);
    if((off!=96 && off!=128 && off!=160) || sf>1 || lm>1 ||
       x!=(int16_t)x || y!=(int16_t)y || z!=(int16_t)z)return 0;
    uint8_t *p=span_live(base,78496,216);
    if(!p)return 0;
    int32_t trans[3]={a,b,c};
    unsigned flags=s32g_live(p+212);
    for(unsigned j=0;j<3;j++){
        const uint8_t *m=p+off+6*j;
        int64_t t=(int64_t)trans[j]*4096+x*s16g_live(m)+y*s16g_live(m+2)+z*s16g_live(m+4);
        if(t< -(1LL<<43) || t>=(1LL<<43))flags|=(t<0?1u<<27:1u<<30)>>j;
        int32_t mac=(int32_t)(sf?t>>12:t);
        put32g_live(p+68+4*j,mac);
        put16g_live(p+32+2*j,satg_live(mac,lm?0:-32768,32767,1u<<(24-j),&flags));
    }
    put32g_live(p+212,flags);
    return 1;
}

/* SF=1, LM=0, MX=0, CV=3. The constant vector lives in the checked
 * module and can change. Read all three components, even when zero.
 * For narrow rotations add the products in 32 bits. Any overflow in
 * either addition recomputes that row wide. The translated stack slot
 * is never accessed in these two modes. */
static inline void rotate216(uint8_t *p,const uint8_t *cv,int x,int y,int z){
    unsigned flags=0;
    #pragma GCC unroll 3
    for(unsigned j=0;j<3;j++){
        const uint8_t *m=p+96+6*j;
        int a=x*s16g_live(m),b=y*s16g_live(m+2),c=z*s16g_live(m+4);
        int partial,dot;
        if(__builtin_add_overflow(a,b,&partial) || __builtin_add_overflow(partial,c,&dot))
            dot=(int32_t)(((int64_t)a+b+c)>>12);
        else dot>>=12;
        int tr=s32g_live(cv+4*j),mac;
        if(__builtin_add_overflow(tr,dot,&mac))flags|=(tr<0?1u<<27:1u<<30)>>j;
        put32g_live(p+68+4*j,mac);
        put16g_live(p+32+2*j,satg_live(mac,-32768,32767,1u<<(24-j),&flags));
    }
    put32g_live(p+212,flags|((flags&0x7f87e000u)?0x80000000u:0));
}
