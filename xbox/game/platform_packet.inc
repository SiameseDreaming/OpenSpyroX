#include "../native_spans.h"
/* Validate the complete offered span for compound records in the fixed OT.
 * On a miss, max_words remains just an upper bound for the scalar route. */
static const uint8_t *ot_wire_live(uint32_t addr,uint32_t words){
    uint32_t offset=addr-(SPYRO_MODULE_BASE+720064u);
    if(!words || words>65536 || (offset&3) || offset>262144-4*words)return NULL;
    return span_live(SPYRO_MODULE_BASE,720064u+offset,words*4);
}
/* Called only with the exact wire span checked by x_live_push_checked. */
static int x_live_packet(uint32_t guest_addr,uint32_t max_words,const uint8_t *p,unsigned checked){
    if(!p || !max_words || max_words!=checked || max_words>12 || max_words>XBOX_packet_MAX_PACKET_WORDS)return 0;
    ++x_bridge_stats.packet_attempts;
    ++x_bridge_stats.packet_valid;
    /* The complete checked wire is already in the live capture buffer.
     * Keep the first legacy preview and its count. Avoid copying up to
     * ten words a second time in ordinary gameplay. */
    if(light_live && x_packet_calls){
        x_bridge_stats.packet_last_addr=guest_addr;
        x_bridge_stats.packet_last_bounded_words=max_words;
        ++x_packet_calls;
        return 1;
    }
    x_bridge_stats.packet_last_addr=x_packet_last.address=guest_addr;
    x_bridge_stats.packet_last_bounded_words=x_packet_last.max_words=x_packet_last.bounded_words=max_words;
    unsigned n=max_words<XBOX_packet_CAPTURE_WORDS?max_words:XBOX_packet_CAPTURE_WORDS;
    x_packet_last.sampled_words=n;
    /* Constant-size diagnostic snapshots for the common polygon lengths. */
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    _Static_assert(XBOX_packet_CAPTURE_WORDS==10,"packet sample width");
    switch(n){
    case 10: __builtin_memcpy(x_packet_last.sample,p,40);break;
    case 9: __builtin_memcpy(x_packet_last.sample,p,36);x_packet_last.sample[9]=0;break;
    case 8: __builtin_memcpy(x_packet_last.sample,p,32);__builtin_memset(x_packet_last.sample+8,0,8);break;
    case 6: __builtin_memcpy(x_packet_last.sample,p,24);__builtin_memset(x_packet_last.sample+6,0,16);break;
    default:
#endif
    {
    unsigned i=0;
    for(;i<n;i++)x_packet_last.sample[i]=x_packet_u32le(p+4*i);
    for(;i<XBOX_packet_CAPTURE_WORDS;i++)x_packet_last.sample[i]=0;
    }
#if __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    }
#endif
    x_packet_last.opcode=x_packet_last.sample[0]>>24;
    x_packet_last.family=x_packet_last.opcode>>5;
    x_packet_last.valid=1;
    if(++x_packet_calls==1)x_packet_first=x_packet_last;
    return 1;
}
