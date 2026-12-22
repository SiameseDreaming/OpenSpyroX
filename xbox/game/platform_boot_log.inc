#include "platform_logo.h"
/* One sample per completed wait/submit, including static holds. No file I/O
 * while the guest runs. Capture the first polygon fade after the RGB logos. */
typedef struct {
    uint32_t yield,wall,elapsed,tick,work,upload,submit,packets,fade,rgb,vbl,draw;
} BootRow;
static BootRow boot_rows[1024];
static uint32_t boot_count,boot_begin,boot_last,boot_upload,boot_poly,boot_status;
static void boot_sample(unsigned submitted,unsigned draw_ms){
    if(!diagnostics_session || boot_count>=1024 || boot_poly>=32)return;
    uint32_t now=GetTickCount();
    Xbox_gpu_GpuStats g=xbox_gpu_gpu_stats();
    unsigned poly=x_capture_capture_records!=0;
    if(poly)++boot_poly;
    boot_rows[boot_count++]=(BootRow){xbox_coop_safe_yield_count,now-boot_last,
        now-boot_begin,pb_get_vbl_counter(),xbox_timing_perf.work_last_ms,x_live_uploads,
        submitted,x_capture_capture_records,poly?g.fade_count:0,poly?g.fade_rgb:0,
        xbox_sync_vsync_waited_vblanks(),draw_ms};
    boot_last=now;
}
static void boot_save(void){
    if(!boot_count || boot_status)return;
    (void)nxMountDrive('E',"\\Device\\Harddisk0\\Partition1\\");
    FILE *f=fopen("E:\\OpenSpyro_BOOT.csv","wb");
    if(!f){boot_status=2;return;}
    int ok=fprintf(f,"yield,wall_ms,elapsed_ms,hardware_tick,worker_ms,logo_upload,submitted,packets,fade_quads,fade_rgb,guest_waits,draw_ms\n")>=0;
    for(unsigned i=0;i<boot_count && ok;i++){
        const BootRow *r=&boot_rows[i];
        ok=fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",r->yield,r->wall,
            r->elapsed,r->tick,r->work,r->upload,r->submit,r->packets,r->fade,r->rgb,r->vbl,r->draw)>=0;
    }
    boot_status=fclose(f)==0 && ok?1:3;
}
