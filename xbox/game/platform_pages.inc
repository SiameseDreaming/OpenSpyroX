unsigned retired_wait,wait_cycles_wait,lookups_wait;
/* Both buffers on each page are consumed together. The two-page pipeline
 * may submit the other page without waiting. Never overwrite a potentially
 * live page until the command queue and graphics engine are both idle. */
static unsigned submitted_live;
uint32_t x_live_breaks,x_live_reuse,x_live_waits,x_live_wait_ms,x_live_timeouts;
static int acquire_live(unsigned page){
    if(page>=2)return 0;
    if(!(submitted_live&(1u<<page)))return 1;
    ++x_live_reuse;
    if(pb_busy()){
        uint32_t start=GetTickCount(),elapsed;
        ++x_live_waits;
        uint64_t begin_wait=xbox_timing_read_tsc();
        do {
            elapsed=GetTickCount()-start;
            if(elapsed>=1000){
                ++x_live_timeouts;x_live_wait_ms+=elapsed;
                return 0;
            }
        }while(pb_busy());
        wait_cycles_wait+=(unsigned)(xbox_timing_read_tsc()-begin_wait);
        x_live_wait_ms+=elapsed;
    }
    submitted_live=0;
    return 1;
}
/* UI thread only. A successful idle observation retires every prior draw.
 * vertex_break_live marks a reused endpoint live again on each submission. */
int busy_wait(void){
    int busy=pb_busy();
    if(!busy && submitted_live){
        submitted_live=0;
        ++retired_wait;
    }
    return busy;
}
