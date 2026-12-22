#pragma once
#include <stdint.h>
extern uint32_t strips_pause[512];
static inline int stripWire_pause(const uint32_t *w,unsigned words){
    if(words!=9 || (w[0]>>24 & 0xfe)!=0x2c)return 0;
    // Texture-page flags may contain dithering or draw-mode bits.
    unsigned page=(w[4]>>16)&0x1ff;
    return (w[2]>>16)==0x3820 && (page-0x88u<4 ||
            ((w[2]&65535)==0 && (w[4]&65535)==128 && (w[6]&65535)==0xdf00));
}
static inline void noteStrip_pause(unsigned i,const uint32_t *w,unsigned words){
    if(i>=16384)return;
    uint32_t bit=1u<<(i&31);
    if(!(i&31))strips_pause[i>>5]=0;
    if(stripWire_pause(w,words))strips_pause[i>>5]|=bit;
}
// The four FT4 strips become GT4 during capture. Limit replacement to the
// original luma palette, page range and strip geometry.
static int backdrop_pause(const uint32_t *r){
    if((r[5]&~2u)!=0x3c)return 0;
    if(r[0]<16384 && (strips_pause[r[0]>>5]&(1u<<(r[0]&31))))return 1;
    return (r[22]>>16)==0x3820 && (((r[25]>>16)&511)-0x88u<4 ||
          ((r[22]&65535)==0 && (r[25]&65535)==128 && (r[28]&65535)==0xdf00));
}
static inline void tint_pause(float *rgb,unsigned command){
    for(unsigned i=0;i<3;i++)rgb[i]=((command>>(8*i))&255)*(1.f/128.f);
}
static void luma_pause(uint16_t *dst,const uint32_t *src,unsigned pitch,const uint8_t *ram){
    // Convert the game's pause CLUT from BGR555 to opaque ARGB1555.
    uint16_t palette[32];
    for(unsigned i=0;i<32;i++){
        const uint8_t *p=ram+0x6f310+2*i;
        unsigned c=p[0]|(p[1]<<8);
        palette[i]=0x8000|((c&31)<<10)|(c&992)|((c>>10)&31);
    }
    // Both surfaces are write-combined on Xbox. Read one 64-byte block
    // before writing its 32-byte result. Use SSE1 only on the Pentium III.
    for(unsigned y=0;y<480;y++,src+=pitch)
        for(unsigned x=0;x<640;x+=16,dst+=16){
            uint32_t pixels[16];
            uint16_t out[16];
#if defined(__SSE__)
            __asm__ volatile(
                "movups 0(%1), %%xmm0\n\t"
                "movups 16(%1), %%xmm1\n\t"
                "movups 32(%1), %%xmm2\n\t"
                "movups 48(%1), %%xmm3\n\t"
                "movups %%xmm0, 0(%0)\n\t"
                "movups %%xmm1, 16(%0)\n\t"
                "movups %%xmm2, 32(%0)\n\t"
                "movups %%xmm3, 48(%0)"
                : : "r"(pixels),"r"(src+x) : "xmm0","xmm1","xmm2","xmm3","memory");
#else
            __builtin_memcpy(pixels,src+x,sizeof pixels);
#endif
            for(unsigned j=0;j<16;j++){
                unsigned c=pixels[j];
                // ha_ConvertRGB15ToLuma8 truncates each channel before weighting.
                unsigned y5=(4*((c>>19)&31)+3*((c>>11)&31)+((c>>3)&31))>>3;
                out[j]=palette[y5];
            }
#if defined(__SSE__)
            __asm__ volatile(
                "movups 0(%1), %%xmm0\n\t"
                "movups 16(%1), %%xmm1\n\t"
                "movups %%xmm0, 0(%0)\n\t"
                "movups %%xmm1, 16(%0)"
                : : "r"(dst),"r"(out) : "xmm0","xmm1","memory");
#else
            __builtin_memcpy(dst,out,sizeof out);
#endif
        }
}
