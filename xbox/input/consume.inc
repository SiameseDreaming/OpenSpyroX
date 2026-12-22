/* Only the consumer owns these two samples and the restart flag. Never
 * read back write-combined device memory. Fade only missing frames and the
 * next 32 valid frames. The completed PCM clock still excludes all silence. */
enum { EDGE_run=32 };
static void consume_live(Ring_live *r,uint8_t *dst,unsigned n){
    unsigned head=__atomic_load_n(&r->head,__ATOMIC_ACQUIRE);
    unsigned available=head-r->tail;
    ++r->callbacks;
    if(!r->primed && available<TARGET_live){memset(dst,0,n*4);return;}
    r->primed=1;
    unsigned take=n<available?n:available;
    unsigned ramp=take<r->restart?take:r->restart;
    for(unsigned i=0;i<ramp;i++){
        const short *src=r->data[(r->tail+i)&(CAP_live-1)];
        int gain=EDGE_run-(int)--r->restart;
        short pair[2]={src[0]*gain/EDGE_run,src[1]*gain/EDGE_run};
        memcpy(dst+4*i,pair,4);
    }
    unsigned off=(r->tail+ramp)&(CAP_live-1),first=CAP_live-off;
    if(first>take-ramp)first=take-ramp;
    if(first)memcpy(dst+ramp*4,r->data[off],first*4);
    if(take>first+ramp)memcpy(dst+(ramp+first)*4,r->data,(take-ramp-first)*4);
    if(take)memcpy(r->played,r->data[(r->tail+take-1)&(CAP_live-1)],4);
    if(n>take){
        unsigned count=n-take<EDGE_run?n-take:EDGE_run;
        for(unsigned i=0;i<count;i++){
            int gain=EDGE_run-1-(int)i;
            short pair[2]={r->played[0]*gain/EDGE_run,r->played[1]*gain/EDGE_run};
            memcpy(dst+4*(take+i),pair,4);
        }
        memset(dst+(take+count)*4,0,(n-take-count)*4);
        ++r->underruns;r->missing+=n-take;r->primed=0;r->restart=EDGE_run;
    }
    __atomic_store_n(&r->tail,r->tail+take,__ATOMIC_RELEASE);
}
