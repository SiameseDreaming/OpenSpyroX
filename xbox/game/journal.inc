/* Called only with the game worker parked. Alternate files so truncating
 * an interrupted write cannot destroy the previous complete snapshot. */
typedef struct {
    unsigned tick,level,next,state,phase;
    int stream;
    unsigned visits,returns,freeKB,vertices,invalid,overflow,alloc,underruns;
} Sample_campaignB;
static unsigned sequence_campaignB,failures_campaignB;
static void journal_campaignB(const Campaign_campaign *c){
    static Sample_campaignB history[16];
    static char csv[4096];
    static unsigned retryAfter;
    if(!c->active || !c->ticks || (c->ticks<retryAfter && !c->done && !c->error))return;
    Sample_campaignB p={c->ticks,c->level,title_word(0x800758b4),c->state,title_word(0x800756ac),
        (int)title_word(0x80075864),c->visits,c->returns};
    if(sequence_campaignB){
        Sample_campaignB last=history[(sequence_campaignB-1)%16];
        if(p.tick==last.tick)return;
        int loading=p.state==GS_LEVEL_LOAD && (p.next==64 || p.level==64);
        if(!c->done && !c->error && p.state==last.state && p.level==last.level &&
           p.visits==last.visits && p.returns==last.returns && p.next==last.next &&
           (!loading || (p.phase==last.phase && p.stream==last.stream && p.tick-last.tick<20)))return;
    }
    MM_STATISTICS m={0};
    m.Length=sizeof m;
    if(!MmQueryStatistics(&m))p.freeKB=m.AvailablePages*4;
    Xbox_gpu_GpuStats g=xbox_gpu_gpu_stats();
    p.vertices=g.vertices;p.invalid=g.invalid;p.overflow=g.overflow;p.alloc=g.alloc_fail;
    p.underruns=ring_live.underruns;
    history[sequence_campaignB%16]=p;
    unsigned seq=sequence_campaignB+1;
    int len=snprintf(csv,sizeof csv,"run,late,seq,tick,level,next,state,phase,stream,visited,returns,free_kb,vertices,invalid,overflow,alloc_fail,underruns\n");
    if(len<0 || (unsigned)len>=sizeof csv){failures_campaignB++;return;}
    for(unsigned i=seq>16?seq-16:0;i<seq;i++){
        Sample_campaignB h=history[i%16];
        int n=snprintf(csv+len,sizeof csv-len,"%u,%u,%u,%u,%u,%u,%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%u\n",
            runId_run,c->late,i+1,h.tick,h.level,h.next,h.state,h.phase,h.stream,h.visits,
            h.returns,h.freeKB,h.vertices,h.invalid,h.overflow,h.alloc,h.underruns);
        if(n<0 || (unsigned)n>=sizeof csv-len){failures_campaignB++;return;}
        len+=n;
    }
    const char *path=seq%2?"D:\\TraceA.csv":"D:\\TraceB.csv";
    if(queue_qa(path,csv,len))sequence_campaignB=seq;
    else {failures_campaignB++;retryAfter=c->ticks+30;}
}
