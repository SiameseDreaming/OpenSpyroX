/* Xbox_packet: fail-closed first GP0 packet inspection. NO packet execution.
 * These values are wasm linear-memory offsets, not guest PS1 RAM addresses.
 */
#include "packet_packet.h"
static Xbox_packet_Packet x_packet_first, x_packet_last;
static uint32_t x_packet_calls, x_packet_invalid, x_packet_empty;
static uint32_t x_packet_tex_ptr, x_packet_tex_mode, x_packet_tex_valid, x_packet_tex_calls;
static uint32_t x_packet_u32le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}

void xbox_packet_packet_reset(void) {
    Xbox_packet_Packet z={0};
    x_packet_first=z;
    x_packet_last=z;
    x_packet_calls=x_packet_invalid=x_packet_empty=0;
    x_packet_tex_ptr=x_packet_tex_mode=x_packet_tex_valid=x_packet_tex_calls=0;
}
int xbox_packet_read_texmode(const uint8_t *wasm,uint64_t size,uint32_t ptr,uint32_t *out) {
    if (!wasm || !out || (uint64_t)ptr > size || UINT64_C(4)>size-(uint64_t)ptr)
        return 0;
    *out=x_packet_u32le(wasm+(size_t)ptr);
    return 1;
}
int xbox_packet_packet_capture(const uint8_t *wasm,uint64_t size,uint32_t addr,uint32_t max_words) {
    Xbox_packet_Packet rec={0};
    uint32_t i;
    rec.address=addr;
    rec.max_words=max_words;
    rec.bounded_words=max_words < XBOX_packet_MAX_PACKET_WORDS ? max_words : XBOX_packet_MAX_PACKET_WORDS;
    ++x_packet_calls;
    if (max_words==0) { ++x_packet_empty; x_packet_last=rec; if(x_packet_calls==1) x_packet_first=rec; return 0; }
    /* Complete buffer check using 64 bits, before taking any 32-bit pointer. */
    if (!wasm || (uint64_t)addr>size ||
        (uint64_t)rec.bounded_words*4u > size-(uint64_t)addr) {
        ++x_packet_invalid;
        x_packet_last=rec;
        if (x_packet_calls==1) x_packet_first=rec;
        return 0;
    }
    rec.valid=1;
    rec.sampled_words=rec.bounded_words<XBOX_packet_CAPTURE_WORDS?rec.bounded_words:XBOX_packet_CAPTURE_WORDS;
    for (i=0; i<rec.sampled_words; ++i)
        rec.sample[i]=x_packet_u32le(wasm+(size_t)addr+4u*i);
    rec.opcode=rec.sample[0]>>24;
    rec.family=rec.opcode>>5;
    x_packet_last=rec;
    if (x_packet_calls==1) x_packet_first=rec;
    return 1;
}
Xbox_packet_Packet xbox_packet_packet_first(void){return x_packet_first;}
Xbox_packet_Packet xbox_packet_packet_last(void){return x_packet_last;}
uint32_t xbox_packet_packet_calls(void){return x_packet_calls;}
uint32_t xbox_packet_packet_invalid(void){return x_packet_invalid;}
uint32_t xbox_packet_packet_empty(void){return x_packet_empty;}
void xbox_packet_texmode_observe(uint32_t p,uint32_t v,int valid){
    x_packet_tex_ptr=p;x_packet_tex_mode=v;x_packet_tex_valid=valid?1u:0u;++x_packet_tex_calls;
}
uint32_t xbox_packet_texmode_pointer(void){return x_packet_tex_ptr;}
uint32_t xbox_packet_texmode_value(void){return x_packet_tex_mode;}
uint32_t xbox_packet_texmode_valid(void){return x_packet_tex_valid;}
uint32_t xbox_packet_texmode_calls(void){return x_packet_tex_calls;}
