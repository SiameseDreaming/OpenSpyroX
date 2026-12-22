/* UI only. Close each checkpoint before any subsequent guest or GPU work.
 * TITLE rows are owned by this thread even if the worker never parks. */
#include "platform_trace.h"
uint32_t x_live_progress;
static unsigned trace_lines,trace_errors,trace_arm;
static uint32_t trace_resume,trace_next;
#ifndef X_live_TRACE_PATH
#define X_live_TRACE_PATH "E:\\OpenSpyro_TRACE.txt"
#endif
void x_live_note(const char *stage,unsigned a,unsigned b){
    if(!trace_arm || trace_lines>=1024)return;
    uint32_t w=x_live_trace_sample();
    FILE *f=fopen(X_live_TRACE_PATH,trace_lines?"ab":"wb");
    if(!f){++trace_errors;return;}
    int ok=fprintf(f,"ms=%u stage=%s frame=%u yield=%u a=%u b=%u worker=%u packets=%u op=%02x errors=%u\n",
        (unsigned)GetTickCount(),stage,title_count,xbox_coop_safe_yield_count,a,b,
        w>>28,w&0xfffffu,(w>>20)&255u,trace_errors)>=0;
    if(fclose(f) || !ok)++trace_errors;
    else ++trace_lines;
}
static void x_live_begin(void){
    (void)nxMountDrive('E',"\\Device\\Harddisk0\\Partition1\\");
    trace_lines=trace_errors=0;
    trace_arm=diagnostics_session;
    x_live_publish(X_live_RUN,0,0);
    x_live_note("launch",0,0);
}
static void x_live_resume_clock(void){
    trace_resume=GetTickCount();trace_next=250;
    x_live_publish(X_live_RUN,0,0);
}
static void x_live_watch(void){
    uint32_t elapsed=(uint32_t)GetTickCount()-trace_resume;
    if(!trace_arm || !trace_next)return;
    if(elapsed<trace_next)return;
    x_live_note("waiting",elapsed,trace_next);
    if(trace_next==3000){
        /* Only the UI's completed rows. Do not drain, join or dereference
         * guest state on this path. */
        unsigned result=title_write("E:\\OpenSpyro_TITLE.csv");
        x_live_note("watch_export",elapsed,result);
    }
    trace_next=trace_next==250?1000:trace_next==1000?3000:trace_next==3000?8000:0;
}
