/* PC-only preprocessing. libcd.c keeps unclipped predictor history. */
#include <stdio.h>
#include <stdlib.h>
#include "pack_assets.h"
#define REQUIRE(x) do{if(!(x)){fprintf(stderr,"Asset conversion failed at line %d\n",__LINE__);return 0;}}while(0)
static void decode_pack(Audio_pack *a,const uint8_t *src){
    static const int f[4]={0,60,115,98},g[4]={0,0,-52,-55};
    memcpy(a->after,a->before,16);
    for(unsigned group=0;group<18;group++){
        const uint8_t *b=src+24+128*group;
        for(unsigned sub=0;sub<4;sub++)for(unsigned ch=0;ch<2;ch++){
            int *h=a->after+2*ch;
            unsigned code=b[4+2*sub+ch],shift=code&15,k=(code>>4)&3;
            int scale=1<<(shift>12?9:12-shift);
            for(unsigned j=0;j<28;j++){
                int v=(b[16+sub+4*j]>>(4*ch))&15;
                int s=(v<8?v:v-16)*scale+(h[0]*f[k]+h[1]*g[k]+32)/64;
                a->samples[((group*4+sub)*28+j)*2+ch]=s<-32768?-32768:s>32767?32767:s;
                h[1]=h[0];h[0]=s;
            }
        }
    }
}
static Header_pack header;
static Block_pack block;
static Audio_pack audio;
static int32_t history[256][256][4];
static unsigned previous[256][256];
/* The caller owns the three streams. Only one conversion may run at a time. */
int convert_pack(FILE *in,FILE *out,FILE *pcm,void (*progress)(unsigned)){
    REQUIRE(__BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__);
    memset(history,0,sizeof history);
    memset(previous,0,sizeof previous);
    header.magic=0x38373158;header.version=1;header.length=length_pack(0);
    memcpy(header.sha,disc_pack,32);
    REQUIRE(!fseek(in,37*2352+24,SEEK_SET) && fread(header.toc,2048,1,in)==1);
    rewind(in);
    REQUIRE(fwrite(&header,HEAD_PACK,1,out)==1);
    header.kind=1;header.length=length_pack(1);
    REQUIRE(fwrite(&header,HEAD_PACK,1,pcm)==1);
    unsigned decoded=0;
    for(unsigned n=0;n<PAGES_PACK;n++){
        if(progress && !(n%128))progress(n);
        memset(&block,0,sizeof block);block.page=n;
        for(unsigned j=0;j<16;j++){
            unsigned i=n*16+j;
            if(i>=SECTORS_PACK)break;
            uint8_t raw[2352];
            REQUIRE(fread(raw,2352,1,in)==1);
            memcpy(block.extra[j],raw,24);
            memcpy(block.data[j],raw+24,2048);
            memcpy(block.extra[j]+24,raw+2072,280);
            if(i<FIRST_PACK || i>=LAST_PACK)continue;
            memset(&audio,0,sizeof audio);
            if((raw[18]&0x44)==0x44 && raw[19]==1){
                unsigned file=raw[16],ch=raw[17];
                audio.lba=i;audio.source=check_pack(raw,2352);
                if(i-previous[file][ch]<=64)memcpy(audio.before,history[file][ch],16);
                decode_pack(&audio,raw);
                previous[file][ch]=i;memcpy(history[file][ch],audio.after,16);
                audio.checksum=check_pack((uint8_t*)&audio+12,PCM_PACK-12);
                decoded++;
            }
            REQUIRE(!fseek(pcm,position_pack(i),SEEK_SET) && fwrite(&audio,PCM_PACK,1,pcm)==1);
        }
        block.checksum=check_pack((uint8_t*)&block+256,BLOCK_PACK-256);
        REQUIRE(fwrite(&block,BLOCK_PACK,1,out)==1);
    }
    REQUIRE(fgetc(in)==EOF && feof(in) && !ferror(in));
    REQUIRE(decoded==181767);
    return 1;
}
#ifndef BUILDER_PACK
int main(int argc,char **argv){
    if(argc!=4)return 1;
    FILE *in=fopen(argv[1],"rb"),*out=fopen(argv[2],"wb"),*pcm=fopen(argv[3],"wb");
    if(!in || !out || !pcm)return 1;
    int ok=convert_pack(in,out,pcm,NULL);
    if(fclose(in) || fclose(out) || fclose(pcm))return 1;
    return ok?0:1;
}
#endif
