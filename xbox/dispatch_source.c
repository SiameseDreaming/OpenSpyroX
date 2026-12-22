#include "dispatch_source.h"
#include <stdint.h>

/* This watch uses only the unchanged 2-MiB guest memory mapping.
   Reading the target through the ORIGINAL validator/accessor is allowed;
   it never extends PS1 RAM, mirrors addresses, or x_dispatch_changes guest bytes.
   A checked-helper INTERVAL is not proof that the helper wrote a word. */
#define X_dispatch_WORD UINT64_C(0x80076F50)
extern uint32_t __real_xbox_memory_guest_valid(uint64_t addr,uint64_t len);
extern uint8_t *__real_xbox_memory_guest_checked(uint64_t addr,uint64_t len);
static const uint8_t *x_dispatch_word_ptr;
static volatile uint32_t x_dispatch_pre_image,x_dispatch_post_image,x_dispatch_latest;
static volatile uint32_t x_dispatch_checks,x_dispatch_overlaps,x_dispatch_changes,x_dispatch_first_seen,x_dispatch_first_origin;
static volatile uint32_t x_dispatch_first_old,x_dispatch_first_new,x_dispatch_first_tick,x_dispatch_first_detect_pc;
static volatile uint32_t x_dispatch_first_prev_pc,x_dispatch_first_prev_addr,x_dispatch_first_prev_len,x_dispatch_first_overlap;
static volatile uint32_t x_dispatch_last_overlap_pc,x_dispatch_last_overlap_addr,x_dispatch_last_overlap_len;
static volatile uint32_t x_dispatch_last_overlap_tick,x_dispatch_last_overlap_word;
static uint32_t x_dispatch_prev_pc,x_dispatch_prev_addr,x_dispatch_prev_len,x_dispatch_prev_overlap;
static uint32_t x_dispatch_image_seen,x_dispatch_checks_seen;
static uint32_t x_dispatch_sample(void) {
    const uint8_t *p=x_dispatch_word_ptr;
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static void x_dispatch_acquire(void) {
    if (!x_dispatch_word_ptr && __real_xbox_memory_guest_valid(X_dispatch_WORD,4u))
        x_dispatch_word_ptr=__real_xbox_memory_guest_checked(X_dispatch_WORD,4u);
}
void xbox_dispatch_source_reset(void) {
    x_dispatch_word_ptr=0;
    x_dispatch_pre_image=x_dispatch_post_image=x_dispatch_latest=0;
    x_dispatch_checks=x_dispatch_overlaps=x_dispatch_changes=x_dispatch_first_seen=x_dispatch_first_origin=0;
    x_dispatch_first_old=x_dispatch_first_new=x_dispatch_first_tick=x_dispatch_first_detect_pc=0;
    x_dispatch_first_prev_pc=x_dispatch_first_prev_addr=x_dispatch_first_prev_len=x_dispatch_first_overlap=0;
    x_dispatch_last_overlap_pc=x_dispatch_last_overlap_addr=x_dispatch_last_overlap_len=0;
    x_dispatch_last_overlap_tick=x_dispatch_last_overlap_word=0;
    x_dispatch_prev_pc=x_dispatch_prev_addr=x_dispatch_prev_len=x_dispatch_prev_overlap=0;
    x_dispatch_image_seen=x_dispatch_checks_seen=0;
}
void xbox_dispatch_source_begin(void) {
    x_dispatch_acquire();
    if (x_dispatch_word_ptr) {x_dispatch_pre_image=x_dispatch_latest=x_dispatch_sample();x_dispatch_image_seen=1u;}
}
void xbox_dispatch_source_after_image(void) {
    uint32_t v;
    x_dispatch_acquire();
    if(!x_dispatch_word_ptr)return;
    v=x_dispatch_sample();x_dispatch_post_image=v;
    if (x_dispatch_image_seen && v!=x_dispatch_latest) {
        ++x_dispatch_changes;
        if (!x_dispatch_first_seen) {
            x_dispatch_first_seen=1;x_dispatch_first_origin=1u;
            x_dispatch_first_old=x_dispatch_latest;x_dispatch_first_new=v;x_dispatch_first_tick=0;
            x_dispatch_first_detect_pc=0;x_dispatch_first_prev_pc=x_dispatch_first_prev_addr=x_dispatch_first_prev_len=x_dispatch_first_overlap=0;
        }
    }
    x_dispatch_latest=v;x_dispatch_image_seen=1;
}
void xbox_dispatch_source_checked(uint64_t addr,uint64_t len,uint32_t pc,uint32_t tick) {
    uint32_t v,overlap;
    if (!x_dispatch_word_ptr)return;
    ++x_dispatch_checks;
    v=x_dispatch_sample();
    if (v!=x_dispatch_latest) {
        ++x_dispatch_changes;
        if (!x_dispatch_first_seen) {
            x_dispatch_first_seen=1;x_dispatch_first_origin=2;
            x_dispatch_first_old=x_dispatch_latest;x_dispatch_first_new=v;x_dispatch_first_tick=tick;
            x_dispatch_first_detect_pc=pc;
            x_dispatch_first_prev_pc=x_dispatch_checks_seen?x_dispatch_prev_pc:0u;
            x_dispatch_first_prev_addr=x_dispatch_checks_seen?x_dispatch_prev_addr:0u;
            x_dispatch_first_prev_len=x_dispatch_checks_seen?x_dispatch_prev_len:0u;
            x_dispatch_first_overlap=x_dispatch_checks_seen?x_dispatch_prev_overlap:0u;
        }
        x_dispatch_latest=v;
    }
    overlap = len!=0u && addr<=X_dispatch_WORD+3u &&
              len<=UINT64_MAX-addr && addr+len>X_dispatch_WORD;
    if (overlap) {
        ++x_dispatch_overlaps;
        x_dispatch_last_overlap_pc=pc;x_dispatch_last_overlap_tick=tick;
        x_dispatch_last_overlap_addr=(uint32_t)addr;
        x_dispatch_last_overlap_len=(uint32_t)len;
        x_dispatch_last_overlap_word=v;
    }
    x_dispatch_prev_pc=pc;x_dispatch_prev_addr=(uint32_t)addr;x_dispatch_prev_len=(uint32_t)len;
    x_dispatch_prev_overlap=overlap;x_dispatch_checks_seen=1;
}
uint32_t xbox_dispatch_source_active(void){return x_dispatch_word_ptr!=0;}
uint32_t xbox_dispatch_source_pre_image(void){return x_dispatch_pre_image;}
uint32_t xbox_dispatch_source_post_image(void){return x_dispatch_post_image;}
uint32_t xbox_dispatch_source_latest(void){return x_dispatch_latest;}
uint32_t xbox_dispatch_source_checks(void){return x_dispatch_checks;}
uint32_t xbox_dispatch_source_overlaps(void){return x_dispatch_overlaps;}
uint32_t xbox_dispatch_source_changes(void){return x_dispatch_changes;}
uint32_t xbox_dispatch_source_first_seen(void){return x_dispatch_first_seen;}
uint32_t xbox_dispatch_source_first_origin(void){return x_dispatch_first_origin;}
uint32_t xbox_dispatch_source_first_old(void){return x_dispatch_first_old;}
uint32_t xbox_dispatch_source_first_new(void){return x_dispatch_first_new;}
uint32_t xbox_dispatch_source_first_tick(void){return x_dispatch_first_tick;}
uint32_t xbox_dispatch_source_first_detect_pc(void){return x_dispatch_first_detect_pc;}
uint32_t xbox_dispatch_source_first_prev_pc(void){return x_dispatch_first_prev_pc;}
uint32_t xbox_dispatch_source_first_prev_addr(void){return x_dispatch_first_prev_addr;}
uint32_t xbox_dispatch_source_first_prev_len(void){return x_dispatch_first_prev_len;}
uint32_t xbox_dispatch_source_first_overlap(void){return x_dispatch_first_overlap;}
uint32_t xbox_dispatch_source_last_overlap_pc(void){return x_dispatch_last_overlap_pc;}
uint32_t xbox_dispatch_source_last_overlap_addr(void){return x_dispatch_last_overlap_addr;}
uint32_t xbox_dispatch_source_last_overlap_len(void){return x_dispatch_last_overlap_len;}
uint32_t xbox_dispatch_source_last_overlap_tick(void){return x_dispatch_last_overlap_tick;}
uint32_t xbox_dispatch_source_last_overlap_word(void){return x_dispatch_last_overlap_word;}
