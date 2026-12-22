/* Xbox_checked: observe guest words as real guest_checked() returns pointers.
 * The returned pointer, guest address, and original checked call behaviour
 * are left unchanged. No new guest allocation, alias, or unbounded reads.
 * Samples represent values before the caller's read OR write, not proof
 * that a particular access was a read. The address supplied by the guest
 * can be 64-bit; only 32-bit PS1 KSEG addresses are sampled here.
 */
#include "checked_checked.h"
#include "actor_actor.h"
#include "image_source.h"
#include "probe_trace.h"
#include "context_context.h"
#include "watch_watch.h"
#include "target_target.h"
#include "origin_origin.h"
#include "dispatch_source.h"
#include "sync_vsync.h"
#include "platform_guest_profile.c"
#include <stdint.h>

/* UI changes this only while parked. Zero restores all observers. */
enum { X_counter_IDLE, X_counter_SAMPLED, X_counter_COUNT };
static volatile uint32_t x_counter_mode;
typedef struct { uint32_t addr, word, pc; } Xbox_checked_Sample;
static volatile Xbox_checked_Sample xbox_checked_ring[XBOX_checked_SLOTS];
static volatile uint32_t xbox_checked_total, xbox_checked_hit_count, xbox_checked_src, xbox_checked_src_pc;
static void xbox_actor_observe(uint32_t addr, uint32_t value, uintptr_t pc);
static void xbox_image_observe(uint32_t addr, uint32_t value, uintptr_t pc);

extern uint8_t* __real_xbox_memory_guest_checked(uint64_t addr, uint64_t size);
extern uint32_t __real_xbox_memory_guest_valid(uint64_t addr, uint64_t size);

void xbox_checked_reset(void) {
  uint32_t i;
  for (i=0; i<XBOX_checked_SLOTS; ++i) {
    xbox_checked_ring[i].addr=0; xbox_checked_ring[i].word=0; xbox_checked_ring[i].pc=0;
  }
  xbox_checked_total=0; xbox_checked_hit_count=0; xbox_checked_src=0; xbox_checked_src_pc=0;
  xbox_actor_reset();
  xbox_image_reset();
}

static void xbox_checked_sample(uint32_t addr, uint32_t word, uint32_t pc) {
  uint32_t slot = xbox_checked_total % XBOX_checked_SLOTS;
  xbox_checked_ring[slot].addr=addr;
  xbox_checked_ring[slot].word=word;
  xbox_checked_ring[slot].pc=pc;
  ++xbox_checked_total;
  if (word == 0x80200008u) {
    ++xbox_checked_hit_count;
    xbox_checked_src=addr;
    xbox_checked_src_pc=pc;
  }
}

/* The project header declares xbox_memory_guest_checked as uint8_t* returning,
 * with two uint64_t parameters.  This must match that production ABI.
 * A checked call has already been validated by the guest before we reach
 * this wrapper. The real checked function still performs its normal checks.
 */
__attribute__((noinline))
uint8_t* __wrap_xbox_memory_guest_checked(uint64_t addr, uint64_t size) {
  /* A sampled wrapper is only a memory-helper access CALL SITE sample.
   * COUNT retains the same workload counter and real checked mapper. */
  uint64_t x_checked_start=0;
  int x_checked_sample;
  uint32_t mode=x_counter_mode;
  if (mode==X_counter_IDLE) return __real_xbox_memory_guest_checked(addr,size);
  if (mode==X_counter_COUNT) {
    ++x_checked.total_checked_calls;
    return __real_xbox_memory_guest_checked(addr,size);
  }
  xbox_checked_guest_tick();
  x_checked_sample=xbox_checked_guest_should_sample();
  if(x_checked_sample)x_checked_start=xbox_timing_read_tsc();
  uint8_t* p=__real_xbox_memory_guest_checked(addr,size);
  /* Record function-range checked helper activity without reading data or
     altering any pointer. Outside actor range, do not call probe code. */
  uintptr_t pc=(uintptr_t)__builtin_return_address(0);
  if (mode==X_counter_SAMPLED) goto record_sample;
  xbox_dispatch_source_checked(addr,size,(uint32_t)pc,
                        xbox_sync_vsync_waited_vblanks());
  xbox_origin_origin_checked(addr,size,(uint32_t)pc,
                       xbox_sync_vsync_waited_vblanks(),p);
  xbox_target_target_checked(addr,size,(uint32_t)pc,
                        xbox_sync_vsync_waited_vblanks());
  xbox_watch_watch_checked(addr,size,(uint32_t)pc,
                       xbox_sync_vsync_waited_vblanks());
  if ((uint32_t)pc >= xbox_probe_actor_start && (uint32_t)pc < xbox_probe_actor_end)
    xbox_probe_observe_checked((uint32_t)pc,(uint32_t)addr,(uint32_t)(addr>>32),
                           (uint32_t)size,(uint32_t)(size>>32),p!=0);
  if (p && size==4u && (addr >> 32)==0u) {
    uint32_t v=((uint32_t)p[0]) | ((uint32_t)p[1]<<8) |
               ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
    xbox_checked_sample((uint32_t)addr,v,(uint32_t)pc);
    xbox_actor_observe((uint32_t)addr, v, pc);
    xbox_image_observe((uint32_t)addr, v, pc);
    if ((uint32_t)pc == xbox_image_source_pc())
      xbox_context_context_observe((uint32_t)addr, v, (uint32_t)pc,
                             xbox_sync_vsync_waited_vblanks());
  }
record_sample:
  if(x_checked_sample)xbox_checked_guest_record((uint32_t)pc,
      xbox_timing_read_tsc()-x_checked_start);
  return p;
}
uint32_t xbox_checked_count(void) { return xbox_checked_total; }
uint32_t xbox_checked_matches(void) { return xbox_checked_hit_count; }
uint32_t xbox_checked_match_source(void) { return xbox_checked_src; }
uint32_t xbox_checked_match_return_pc(void) { return xbox_checked_src_pc; }
static uint32_t xbox_checked_slot(uint32_t newest) {
  if (newest >= XBOX_checked_SLOTS || newest >= xbox_checked_total) return XBOX_checked_SLOTS;
  return (xbox_checked_total - 1u - newest) % XBOX_checked_SLOTS;
}
uint32_t xbox_checked_sample_address(uint32_t newest) {
  uint32_t slot=xbox_checked_slot(newest);
  return slot==XBOX_checked_SLOTS?0u:xbox_checked_ring[slot].addr;
}
uint32_t xbox_checked_sample_word(uint32_t newest) {
  uint32_t slot=xbox_checked_slot(newest);
  return slot==XBOX_checked_SLOTS?0u:xbox_checked_ring[slot].word;
}
uint32_t xbox_checked_sample_pc(uint32_t newest) {
  uint32_t slot=xbox_checked_slot(newest);
  return slot==XBOX_checked_SLOTS?0u:xbox_checked_ring[slot].pc;
}
uint32_t xbox_checked_canonical_valid(void) {
  /* Probe the first 2MiB window's +8 address. Do not normalize/mirror
   * the failed address or claim this proves that mirroring is correct. */
  return (__real_xbox_memory_guest_valid(UINT64_C(0x80000008),UINT64_C(4)) & 0xffu) != 0u;
}


/* Xbox_actor: trace the exact checked load at ha_EmitActorDrawList+0x27F9.
 * Offset confirmed in the same generated game_worker.obj disassembly.
 * The field is the 4-byte guest word at actor+0x18. The caller reads the
 * returned pointer directly after this wrapper. Record its pre-read value.
 * Never normalize invalid addresses or resume a trapped guest.
 */
#define XBOX_actor_ACTOR_SLOTS 4u
#define XBOX_actor_ACTOR_RETURN_OFFSET 0x27F9u
/* COFF game object has a local (t) actor symbol, which cannot be linked to
 * from this wrapper. Its .text offset relative to the GLOBAL (T) ctor symbol
 * is 0x000E2910. xbox_actor_prepare.py validates both symbols in the actual
 * host-build object before linking. */
#define XBOX_actor_ACTOR_FROM_CTORS 0x000E2910u
#define XBOX_actor_EDGE_MIN 0x801FF000u
#define XBOX_actor_EDGE_MAX 0x80201000u
typedef struct {uint32_t addr, value, pc;} Xbox_actor_Entry;
static volatile Xbox_actor_Entry xbox_actor_actor_ring[XBOX_actor_ACTOR_SLOTS];
static volatile uint32_t xbox_actor_actor_total;
static volatile uint32_t xbox_actor_edge_total, xbox_actor_edge_addr, xbox_actor_edge_value, xbox_actor_edge_pc_val;

static uintptr_t xbox_actor_actor_symbol(void) {
#ifdef XBOX_actor_HOST_TEST
  return (uintptr_t)0x000F0000u;
#elif (defined(__i386__) || defined(_M_IX86)) && (defined(__GNUC__) || defined(__clang__))
  uintptr_t base;
  /* Runtime anchor relocates with the linked .text; relative offset was
   * checked against the exact COFF guest object during preflight. */
  __asm__ volatile("movl $_w2c_spyro_0x5F_wasm_call_ctors, %0" : "=r"(base));
  return base + XBOX_actor_ACTOR_FROM_CTORS;
#else
#error Xbox_actor production pointer-to-symbol lookup requires i386
#endif
}
void xbox_actor_reset(void) {
  uint32_t i;
  for (i=0;i<XBOX_actor_ACTOR_SLOTS;++i)
    xbox_actor_actor_ring[i].addr=xbox_actor_actor_ring[i].value=xbox_actor_actor_ring[i].pc=0u;
  xbox_actor_actor_total=0u; xbox_actor_edge_total=0u;
  xbox_actor_edge_addr=xbox_actor_edge_value=xbox_actor_edge_pc_val=0u;
}
uint32_t xbox_actor_actor_base(void) {return (uint32_t)xbox_actor_actor_symbol();}
uint32_t xbox_actor_target_pc(void) {return (uint32_t)(xbox_actor_actor_symbol()+XBOX_actor_ACTOR_RETURN_OFFSET);}
static void xbox_actor_observe(uint32_t addr, uint32_t value, uintptr_t pc) {
  if (value >= XBOX_actor_EDGE_MIN && value <= XBOX_actor_EDGE_MAX) {
    ++xbox_actor_edge_total; xbox_actor_edge_addr=addr;
    xbox_actor_edge_value=value; xbox_actor_edge_pc_val=(uint32_t)pc;
  }
  if (pc == xbox_actor_actor_symbol()+XBOX_actor_ACTOR_RETURN_OFFSET) {
    uint32_t slot=xbox_actor_actor_total % XBOX_actor_ACTOR_SLOTS;
    xbox_actor_actor_ring[slot].addr=addr;
    xbox_actor_actor_ring[slot].value=value;
    xbox_actor_actor_ring[slot].pc=(uint32_t)pc;
    ++xbox_actor_actor_total;
  }
}
#ifdef XBOX_actor_HOST_TEST
void xbox_actor_test_observe(uint32_t addr, uint32_t value, uint32_t pc) {
  xbox_actor_observe(addr,value,(uintptr_t)pc);
}
#endif
uint32_t xbox_actor_actor_reads(void) {return xbox_actor_actor_total;}
static uint32_t xbox_actor_actor_slot(uint32_t newest) {
  if (newest >= XBOX_actor_ACTOR_SLOTS || newest >= xbox_actor_actor_total) return XBOX_actor_ACTOR_SLOTS;
  return (xbox_actor_actor_total-1u-newest) % XBOX_actor_ACTOR_SLOTS;
}
uint32_t xbox_actor_actor_addr(uint32_t newest) {
  uint32_t i=xbox_actor_actor_slot(newest);
  return i == XBOX_actor_ACTOR_SLOTS ? 0u : xbox_actor_actor_ring[i].addr;
}
uint32_t xbox_actor_actor_word(uint32_t newest) {
  uint32_t i=xbox_actor_actor_slot(newest);
  return i == XBOX_actor_ACTOR_SLOTS ? 0u : xbox_actor_actor_ring[i].value;
}
uint32_t xbox_actor_actor_pc(uint32_t newest) {
  uint32_t i=xbox_actor_actor_slot(newest);
  return i == XBOX_actor_ACTOR_SLOTS ? 0u : xbox_actor_actor_ring[i].pc;
}
uint32_t xbox_actor_edge_count(void) {return xbox_actor_edge_total;}
uint32_t xbox_actor_edge_source(void) {return xbox_actor_edge_addr;}
uint32_t xbox_actor_edge_word(void) {return xbox_actor_edge_value;}
uint32_t xbox_actor_edge_pc(void) {return xbox_actor_edge_pc_val;}

/* Xbox_image: capture the pointer-source load in the ORIGINAL guest object.
 * Verified object instruction sequence:
 *   ha_EmitActorDrawList+0xBE1: call xbox_memory_guest_checked
 *   ha_EmitActorDrawList+0xBE6: returned pointer then dereferenced
 *   +0xBEB: resulting guest word stored to local +0x84
 *   +0x2BDB: local copied to another local +0x18
 *   +0x307A: local read as base, +8; +0x308D: validation call returns
 * These are static observations of this generated COFF object; differing
 * builds must be rejected, not treated as the same guest code.
 * This diagnostic captures only the 4-byte PRE-READ value at +0xBE6;
 * no guest access is permitted unless __real_guest_checked succeeds.
 */
#define XBOX_image_SOURCE_SLOTS 4u
#define XBOX_image_SOURCE_RETURN_OFFSET 0x00000BE6u
#define XBOX_image_FAIL_RETURN_OFFSET   0x0000308Du
typedef struct {uint32_t addr, word, pc;} Xbox_image_Source;
static volatile Xbox_image_Source xbox_image_source_ring[XBOX_image_SOURCE_SLOTS];
static volatile uint32_t xbox_image_source_total, xbox_image_boundary_count;
void xbox_image_reset(void) {
  uint32_t i;
  for(i=0;i<XBOX_image_SOURCE_SLOTS;++i)
    xbox_image_source_ring[i].addr=xbox_image_source_ring[i].word=xbox_image_source_ring[i].pc=0;
  xbox_image_source_total=xbox_image_boundary_count=0;
}
uint32_t xbox_image_source_pc(void) {return xbox_actor_actor_base()+XBOX_image_SOURCE_RETURN_OFFSET;}
uint32_t xbox_image_fail_pc(void) {return xbox_actor_actor_base()+XBOX_image_FAIL_RETURN_OFFSET;}
static void xbox_image_observe(uint32_t addr, uint32_t word, uintptr_t pc) {
  if ((uint32_t)pc != xbox_image_source_pc()) return;
  {
    uint32_t slot=xbox_image_source_total % XBOX_image_SOURCE_SLOTS;
    xbox_image_source_ring[slot].addr=addr;
    xbox_image_source_ring[slot].word=word;
    xbox_image_source_ring[slot].pc=(uint32_t)pc;
    ++xbox_image_source_total;
    if (word==0x80200000u) ++xbox_image_boundary_count;
  }
}
#ifdef XBOX_actor_HOST_TEST
void xbox_image_test_observe(uint32_t addr, uint32_t word, uint32_t pc) {
  xbox_image_observe(addr, word, (uintptr_t)pc);
}
#endif
uint32_t xbox_image_source_reads(void) {return xbox_image_source_total;}
uint32_t xbox_image_boundary_reads(void) {return xbox_image_boundary_count;}
static uint32_t xbox_image_slot(uint32_t newest) {
  if (newest>=XBOX_image_SOURCE_SLOTS || newest>=xbox_image_source_total) return XBOX_image_SOURCE_SLOTS;
  return (xbox_image_source_total-1u-newest) % XBOX_image_SOURCE_SLOTS;
}
uint32_t xbox_image_source_addr(uint32_t newest) {
  uint32_t i=xbox_image_slot(newest);
  return i==XBOX_image_SOURCE_SLOTS ? 0 : xbox_image_source_ring[i].addr;
}
uint32_t xbox_image_source_word(uint32_t newest) {
  uint32_t i=xbox_image_slot(newest);
  return i==XBOX_image_SOURCE_SLOTS ? 0 : xbox_image_source_ring[i].word;
}
uint32_t xbox_image_source_return_pc(uint32_t newest) {
  uint32_t i=xbox_image_slot(newest);
  return i==XBOX_image_SOURCE_SLOTS ? 0 : xbox_image_source_ring[i].pc;
}
