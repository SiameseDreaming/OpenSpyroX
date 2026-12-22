/* Worker writes only during a sampled opening update. UI changes sampling
 * at a cooperative park. The stop report needs no live guest pointers. */
uint32_t x_live_sample;
typedef struct {
    uint32_t actor,type,secondary,phase,count,bytes,peak;
    uint64_t cycles;
} Actor_live;
static struct {
    Actor_live rows[192];
    uint32_t used,dropped,rejected,ms,frames,samples[4];
} costs_live;

static void sample_live(unsigned opening,unsigned ms){
    x_live_sample=0;
    if(!opening){costs_live.ms=costs_live.frames=0;return;}
    costs_live.ms+=ms;
    unsigned t=costs_live.ms;
    if((costs_live.frames++&3u) || t<5000 || t>=16000)return;
    x_live_sample=t<8000?1:t<12000?2:3;
    ++costs_live.samples[x_live_sample];
}
void x_live_cost(uint32_t draw,uint32_t first,uint32_t end,uint32_t cycles,uint32_t secondary){
    uint32_t off=draw-0x800712f4u,actor;
    uint16_t type;
    if(!x_live_sample || x_live_sample>3 || end<=first)return;
    if(off>0xc00u-56 || off%56 || end-first>65536 || !xbox_memory_guest_valid(draw,56))
        goto invalid;
    memcpy(&actor,xbox_memory_guest_checked(draw,56)+52,4);
    if(!actor || !xbox_memory_guest_valid(actor,56))goto invalid;
    memcpy(&type,xbox_memory_guest_checked(actor,56)+54,2);
    unsigned i=0;
    for(;i<costs_live.used;i++){
        Actor_live *r=&costs_live.rows[i];
        if(r->actor==actor && r->type==type && r->secondary==secondary && r->phase==x_live_sample)break;
    }
    if(i==192){++costs_live.dropped;return;}
    Actor_live *r=&costs_live.rows[i];
    if(i==costs_live.used){
        ++costs_live.used;
        r->actor=actor;r->type=type;r->secondary=secondary;r->phase=x_live_sample;
    }
    ++r->count;r->bytes+=end-first;r->cycles+=cycles;
    if(cycles>r->peak)r->peak=cycles;
    return;
invalid:
    ++costs_live.rejected;
}
static void write_costs_live(FILE *f){
    fprintf(f,"actor_samples_before=%u entrance=%u after=%u rejected=%u dropped=%u\n",
        costs_live.samples[1],costs_live.samples[2],costs_live.samples[3],costs_live.rejected,costs_live.dropped);
    for(unsigned i=0;i<costs_live.used;i++){
        Actor_live *r=&costs_live.rows[i];
        fprintf(f,"actor=%08X type=%04X secondary=%u phase=%u calls=%u bytes=%u total_us=%u peak_cycles=%u\n",
            r->actor,r->type,r->secondary,r->phase,r->count,r->bytes,(unsigned)(r->cycles/733),r->peak);
    }
}
