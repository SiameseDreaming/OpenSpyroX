/* TITLE overflow only. The fixed records remain hot for ordinary intervals.
 * Each extra packet owns its canonical words. Consecutive packets share the
 * exact draw state, including blend mode. No guest pointers survive a draw. */
#include <stdlib.h>
#define SPILL_BLOCK 1024u
#define SPILL_BLOCKS ((X_live_LIMIT-X_capture_MAX_RECORDS)/SPILL_BLOCK)
typedef struct {uint32_t address,n,state,words[12];} ExtraPacket;
typedef struct {uint32_t vblank,flush,draw[14];} ExtraState;
static ExtraPacket *extra[SPILL_BLOCKS];
static ExtraState *states[SPILL_BLOCKS];
static uint32_t nstates,offset_live,spill_live;
X_live_Burst x_live_peak;
void x_live_spill_enable(unsigned on){spill_live=on;}
static void release_live(void){
    for(unsigned i=0;i<SPILL_BLOCKS && extra[i];i++){
        free(extra[i]);extra[i]=NULL;
        free(states[i]);states[i]=NULL;
    }
    nstates=0;
}
static int save_live(const uint32_t *r){
    unsigned i=r[0]-X_capture_MAX_RECORDS,b=i/SPILL_BLOCK;
    if(b>=SPILL_BLOCKS)return 0;
    if(!extra[b]){
        extra[b]=malloc(SPILL_BLOCK*sizeof(ExtraPacket));
        if(!extra[b])return 0;
        status79.spill_bytes+=SPILL_BLOCK*sizeof(ExtraPacket);
    }
    ExtraState s={r[1],r[2],{0}};
    memcpy(s.draw,r+6,sizeof s.draw);
    if(!nstates || memcmp(&s,&states[(nstates-1)/SPILL_BLOCK][(nstates-1)%SPILL_BLOCK],sizeof s)){
        unsigned k=nstates/SPILL_BLOCK;
        if(k>=SPILL_BLOCKS)return 0;
        if(!states[k]){
            states[k]=malloc(SPILL_BLOCK*sizeof(ExtraState));
            if(!states[k])return 0;
            status79.spill_bytes+=SPILL_BLOCK*sizeof(ExtraState);
        }
        states[k][nstates%SPILL_BLOCK]=s;
        ++nstates;
    }
    ExtraPacket *p=&extra[b][i%SPILL_BLOCK];
    p->address=r[3];p->n=r[4];p->state=nstates-1;
    memcpy(p->words,r+20,sizeof p->words);
    return 1;
}
static const uint32_t *restore_live(unsigned index){
    static uint32_t r[32];
    unsigned i=index-X_capture_MAX_RECORDS;
    if(index>=X_live_LIMIT || !extra[i/SPILL_BLOCK])return NULL;
    const ExtraPacket *p=&extra[i/SPILL_BLOCK][i%SPILL_BLOCK];
    if(p->state>=nstates)return NULL;
    const ExtraState *s=&states[p->state/SPILL_BLOCK][p->state%SPILL_BLOCK];
    r[0]=index;r[1]=s->vblank;r[2]=s->flush;r[3]=p->address;
    r[4]=p->n;r[5]=p->words[0]>>24;
    memcpy(r+6,s->draw,sizeof s->draw);
    memcpy(r+20,p->words,sizeof p->words);
    return r;
}
void x_live_view(unsigned base){offset_live=base;}
void x_live_peak_check(void){
    if(status79.count>x_live_peak.packets)
        x_live_peak=(X_live_Burst){status79.count,status79.flushes,status79.clears,status79.vblanks,
            status79.spill_bytes,status79.last_clear};
}
