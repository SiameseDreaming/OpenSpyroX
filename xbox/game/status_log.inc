/* UI only. Record once per parked capture. Mark submission separately
 * so a CPU-only preview cannot be mistaken for an NV2A validation. */
typedef struct {uint32_t yield,packets,blend,decoded,skipped,rgb,submitted;} X_blend_Frame;
static X_blend_Frame x_blend_log[256];
static uint32_t x_blend_count,x_blend_request,x_blend_status;
static void x_blend_export(void){
    (void)nxMountDrive('E',"\\Device\\Harddisk0\\Partition1\\");
    FILE *f=fopen("E:\\OpenSpyro_FADE.csv","wb");
    x_blend_request=0;
    x_blend_status=2;
    if(!f)return;
    int ok=fprintf(f,"yield,packets,blend_packets,abr2_decoded,alpha_skipped,last_rgb24,submitted\n")>=0;
    for(uint32_t i=0;ok && i<x_blend_count;i++){
        const X_blend_Frame *r=&x_blend_log[i];
        ok=fprintf(f,"%u,%u,%u,%u,%u,%u,%u\n",r->yield,r->packets,r->blend,r->decoded,
                   r->skipped,r->rgb,r->submitted)>=0;
    }
    if(fclose(f)==0 && ok)x_blend_status=1;
}
