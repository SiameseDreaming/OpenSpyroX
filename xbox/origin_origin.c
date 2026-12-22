#include "origin_origin.h"
#include <stdint.h>

/* Verified against the actual i386 COFF game_worker.obj:
   GamestateDraw starts at .text+0x006D8D50.
   Source checked-pointer return at +0x10A, then mov (%eax),%edi at +0x10D.
   Destination checked-pointer return at +0x13E, then mov %edi,(%eax) at +0x14D.
   Next checked-pointer return at +0x175. All native PCs are relocated
   relative to the exported constructor symbol in the same object.
   The preflight refuses a different game object or changed instruction bytes. */
#define X_origin_DRAW_FROM_CTORS 0x006D8D50u
#define X_origin_SOURCE_RET 0x010Au
#define X_origin_DEST_RET   0x013Eu
#define X_origin_STORE      0x014Du
#define X_origin_NEXT_RET   0x0175u
#define X_origin_TARGET     0x800757B0u

static uint32_t xbox_origin_read_le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
uint32_t xbox_origin_draw_base(void) {
#ifdef XBOX_origin_HOST_TEST
    return 0x00400000u;
#elif (defined(__i386__) || defined(_M_IX86)) && (defined(__GNUC__) || defined(__clang__))
    uintptr_t base;
    __asm__ volatile("movl $_w2c_spyro_0x5F_wasm_call_ctors, %0" : "=r"(base));
    return (uint32_t)(base + X_origin_DRAW_FROM_CTORS);
#else
#error Xbox_origin requires i386 COFF and exported constructor anchor
#endif
}
uint32_t xbox_origin_source_pc(void) { return xbox_origin_draw_base() + X_origin_SOURCE_RET; }
uint32_t xbox_origin_destination_pc(void) { return xbox_origin_draw_base() + X_origin_DEST_RET; }
uint32_t xbox_origin_after_pc(void) { return xbox_origin_draw_base() + X_origin_NEXT_RET; }
uint32_t xbox_origin_store_pc(void) { return xbox_origin_draw_base() + X_origin_STORE; }

typedef struct {
    uint32_t src_addr, src_word, src_tick;
    uint32_t dst_addr, dst_before, dst_after, dst_tick;
} Xbox_origin_Sample;
static volatile Xbox_origin_Sample latest, first;
static const uint8_t *pending_dst;
static uint32_t pending_source, pending_destination;
static volatile uint32_t sources, destinations, completed, changed, first_present;

void xbox_origin_origin_reset(void) {
    sources=destinations=completed=changed=first_present=0;
    pending_dst=0; pending_source=pending_destination=0;
    latest.src_addr=latest.src_word=latest.src_tick=0;
    latest.dst_addr=latest.dst_before=latest.dst_after=latest.dst_tick=0;
    first.src_addr=first.src_word=first.src_tick=0;
    first.dst_addr=first.dst_before=first.dst_after=first.dst_tick=0;
}
void xbox_origin_origin_checked(uint64_t addr, uint64_t size, uint32_t pc,
                           uint32_t tick, const uint8_t *p) {
    if (pc == xbox_origin_source_pc()) {
        ++sources;
        pending_source=(size==4u && p!=0 && (addr>>32)==0);
        /* p comes from the unchanged real checked accessor, and size is 4. */
        latest.src_addr=(uint32_t)addr;
        latest.src_word=pending_source?xbox_origin_read_le32(p):0u;
        latest.src_tick=tick;
    } else if (pc == xbox_origin_destination_pc()) {
        ++destinations;
        pending_destination=(size==4u && p!=0 && (addr>>32)==0);
        latest.dst_addr=(uint32_t)addr;
        latest.dst_before=pending_destination?xbox_origin_read_le32(p):0u;
        latest.dst_after=0;
        latest.dst_tick=tick;
        pending_dst=pending_destination?p:0;
    } else if (pc == xbox_origin_after_pc() && pending_destination) {
        /* One checked call after the instruction 'mov %edi,(%eax)' has run.
           Read only the same originally checked, valid host pointer.
           We do not read guest addresses or alias PS1 memory directly. */
        latest.dst_after=xbox_origin_read_le32(pending_dst);
        ++completed;
        if (latest.dst_before!=latest.dst_after) {
            ++changed;
            if (!first_present && pending_source &&
                latest.dst_addr==X_origin_TARGET) {
                first=latest;
                first_present=1;
            }
        }
        pending_destination=0;
        pending_dst=0;
    }
}
uint32_t xbox_origin_source_count(void){return sources;}
uint32_t xbox_origin_destination_count(void){return destinations;}
uint32_t xbox_origin_completed_count(void){return completed;}
uint32_t xbox_origin_changed_count(void){return changed;}
uint32_t xbox_origin_first_captured(void){return first_present;}
uint32_t xbox_origin_source_addr(void){return latest.src_addr;}
uint32_t xbox_origin_source_word(void){return latest.src_word;}
uint32_t xbox_origin_source_tick(void){return latest.src_tick;}
uint32_t xbox_origin_destination_addr(void){return latest.dst_addr;}
uint32_t xbox_origin_destination_before(void){return latest.dst_before;}
uint32_t xbox_origin_destination_after(void){return latest.dst_after;}
uint32_t xbox_origin_destination_tick(void){return latest.dst_tick;}
uint32_t xbox_origin_first_source_addr(void){return first.src_addr;}
uint32_t xbox_origin_first_source_word(void){return first.src_word;}
uint32_t xbox_origin_first_destination_before(void){return first.dst_before;}
uint32_t xbox_origin_first_destination_after(void){return first.dst_after;}
uint32_t xbox_origin_first_tick(void){return first.dst_tick;}
