#pragma once
#include <stdint.h>
#include <string.h>
/* Retail SCUS-94228, one MODE2/2352 track. Both files stay below LONG_MAX. */
enum { RAW_live=2352, SECTORS_live=281270, TOTAL_live=RAW_live*SECTORS_live,
       PAGE_live=16, PAGES_live=(SECTORS_live+15)/16, BLOCK_live=37888,
       FIRST_live=60000, LAST_live=263512, STRIDE_live=(LAST_live-FIRST_live)/8,
       HEAD_live=4096, PCM_live=8192 };
typedef struct {
    uint32_t magic,version,length,kind;
    uint8_t sha[32],reserved[2000],toc[2048];
} Header_live;
typedef struct {
    uint32_t page,checksum;
    uint8_t unused[248],data[16][2048],extra[16][304];
} Block_live;
typedef struct {
    uint32_t lba,source,checksum;
    int32_t before[4],after[4];
    uint8_t unused[84];
    int16_t samples[4032];
} Audio_live;
_Static_assert(sizeof(Header_live)==HEAD_live && sizeof(Block_live)==BLOCK_live && sizeof(Audio_live)==PCM_live,"asset format");
static const uint8_t disc_live[32]={0xfc,0x86,0x6b,0x2a,0x02,0xe0,0x10,0xa6,0x65,0x8f,0x8a,0xf2,0xde,0x28,0xbb,0x30,0x01,0xeb,0x33,0x51,0x3e,0x59,0x24,0xaf,0x01,0x4e,0x35,0x64,0x3c,0x6d,0xee,0x37};
static inline uint32_t check_live(const void *data,unsigned n){
    const uint8_t *p=data;
    uint32_t hash=2166136261u;
    for(unsigned i=0;i<n;i+=4){
        uint32_t word;memcpy(&word,p+i,4);hash=(hash^word)*16777619u;
    }
    return hash;
}
static inline uint32_t position_live(unsigned sector){
    unsigned i=sector-FIRST_live;
    return HEAD_live+PCM_live*((i%8)*STRIDE_live+i/8);
}
static inline unsigned length_live(unsigned audio){
    return HEAD_live+(audio?PCM_live*(LAST_live-FIRST_live):BLOCK_live*PAGES_live);
}
