/* UI only while the guest is parked. The recorder owns its storage again
 * at the next capture reset. Keep the original packet validation separate. */
extern Packet *lab_records_bench(unsigned count);
static unsigned lab_count,lab_wait,lab_ready,lab_active,lab_saved,lab_error,lab_model;
static Scene lab_scene;
static struct {unsigned reads,replay;} extra_tour[TOTAL];
static unsigned lab_prepare(X_capture_CaptureStatus *cs){
    lab_active=0;
    if(!lab_mode || lab_error || lab_count>=TOTAL || !cs->count)return 0;
    if(++lab_wait>1200){lab_error=1;return 0;}
    if(title_word(0x800757d8u) || title_word(0x80075714u) ||
       title_word(0x8007596cu)!=10 || (int32_t)title_word(0x80075864u)>=0){
        if(lab_ready>=90)lab_error=2;
        return 0;
    }
    if(cs->dropped || cs->bad_pointer || cs->count>X_capture_MAX_RECORDS){lab_error=3;return 0;}
    Packet *p=lab_records_bench(0);
    if(!p){lab_error=4;return 0;}
    if(lab_ready<90){
        ++lab_ready;
        if(lab_ready>=40 && !lab_model)lab_model=snapshot_bench(p,cs->count,precision_live.captured);
        return 0;
    }
    lab_wait=0;
    uint64_t start=xbox_timing_read_tsc();
    lab_scene=generate_bench(p,lab_count);
    if(!lab_scene.count || lab_scene.count>X_capture_MAX_RECORDS){lab_error=5;return 0;}
    memset(precision_live.captured,0,lab_scene.count*sizeof precision_live.captured[0]);
    lab_records_bench(lab_scene.count);
    cs->count=lab_scene.count;
    cs->blend_packets=lab_scene.blends;
    lab_scene.build=(unsigned)(xbox_timing_read_tsc()-start)/733;
    lab_active=1;
    return 1;
}
static void lab_log(const TitleRow *r,Xbox_gpu_GpuStats g){
    if(!lab_active || lab_count>=TOTAL)return;
    extern unsigned refill_texels_audio;
    extra_tour[lab_count].reads=r->reads;extra_tour[lab_count].replay=r->replay;
    lab_rows[lab_count++]=(LabRow){title_count,lab_original,r->ms,pending_frame_live.worker/733,
        g.atlas_cycles/733,g.decode_cycles/733,g.vertices,g.patches,g.valid_textured,g.runs,
        g.batches,r->free_pages,pending_frame_live.waits,pending_frame_live.busy,
        (submit_cycles_live-gpu_start_live)/733,submissions_motion,
        g.alloc_fail+g.missing_textures+g.overflow+g.invalid+g.unsupported,refill_texels_audio,lab_scene};
    lab_active=0;
}
static const char *const lab_names[]={"baseline","crowd","bots","triangles","quads",
    "textures","churn","fill","alpha","switches","mixed","mesh"};
_Static_assert(sizeof lab_names/sizeof *lab_names==LAB_LEVELS,"level lab_names");
static void lab_summary(void){
    FILE *f=fopen("E:\\OpenSpyro_LIMITS.csv","wb");
    if(!f)return;
    int ok=fputs("scene,step,load,actors,packets,vertices,patches,runs,ms,frames,submissions,over40,peak_ms,errors,limited\n",f)>=0;
    for(unsigned end=LAB_TICKS;ok && end<=lab_count;end+=LAB_TICKS){
        LabRow *r=lab_rows+end-1;
        unsigned ms=0,flips=0,slow=0,peak=0,errors=0;
        for(unsigned i=end-LAB_TICKS;i<end;i++){
            LabRow *v=lab_rows+i;
            errors+=v->errors;
            if(i<end-LAB_TICKS+LAB_WARM)continue;
            ms+=v->ms;flips+=v->submissions;slow+=v->ms>40;
            if(v->ms>peak)peak=v->ms;
        }
        ok=fprintf(f,"%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            lab_names[r->s.level],r->s.step,r->s.load,r->s.actors,r->s.count,r->vertices,
            r->patches,r->runs,ms,LAB_TICKS-LAB_WARM,flips,slow,peak,errors,r->s.limited)>=0;
    }
    lab_saved=fclose(f)==0 && ok;
}
static void lab_save(void){
    if((!lab_mode && !suite_tour.lab_done) || lab_saved)return;
    FILE *f=fopen("E:\\OpenSpyro_LAB.csv","wb");
    if(!f)return;
    int ok=fputs("level,step,tick,load,limited,actors,pairs,contacts,packets,blends,build_us,frame,guest_packets,wall_ms,worker_us,atlas_us,decode_us,vertices,patches,textured,runs,batches,free_pages,waits,busy,submit_us,submissions,errors,refill_texels,framebuffer_reads_total,replay_tenths_ms\n",f)>=0;
    char buf[8192];
    unsigned used=0;
    for(unsigned i=0;ok && i<lab_count;i++){
        LabRow *r=lab_rows+i;
        Scene s=r->s;

        unsigned vals[]={s.level,s.step,s.tick,s.load,s.limited,s.actors,s.pairs,s.contacts,
            s.count,s.blends,s.build,r->frame,r->guest,r->ms,r->worker,r->atlas,r->decode,
            r->vertices,r->patches,r->textured,r->runs,r->batches,r->free_pages,r->waits,r->busy,
            r->submit,r->submissions,r->errors,r->texels,extra_tour[i].reads,extra_tour[i].replay};
        unsigned n=sizeof vals/sizeof *vals;
        if(used+11*n>sizeof buf){ok=fwrite(buf,1,used,f)==used;used=0;}
        for(unsigned j=0;j<n;j++){
            unsigned v=vals[j],k=0;
            char digits[10];
            do{digits[k++]='0'+v%10;v/=10;}while(v);
            while(k)buf[used++]=digits[--k];
            buf[used++]=j+1==n?'\n':',';
        }
    }
    if(used && fwrite(buf,1,used,f)!=used)ok=0;
    if(fclose(f)==0 && ok)lab_summary();
}
