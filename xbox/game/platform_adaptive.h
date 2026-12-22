#ifndef XBOX_native_ADAPTIVE_H
#define XBOX_native_ADAPTIVE_H
/* Six-frame windows ignore isolated scheduling spikes. Depth units are
 * 1/32 of the original terrain threshold. No changes to object visibility. */
typedef struct {
    unsigned level, units, count, wall, work, packets, slow;
} Adaptive_live;
static inline unsigned depth_live(const Adaptive_live *a,unsigned level){
    return (a->level==level && a->units>=32 && a->units<=96?a->units:32u)<<10;
}
static inline void observe_detail_live(Adaptive_live *a,unsigned level,unsigned ms,unsigned worker,
                              unsigned atlas,unsigned decode,unsigned packets){
    if(!a->units || level!=a->level)*a=(Adaptive_live){.level=level,.units=32};
    if(!ms || !packets)return;
    unsigned work=(worker>64?64:worker)*10u+atlas/73300u+decode/73300u;
    a->wall+=ms>50?50:ms;
    a->work+=work>500?500:work;
    a->packets+=packets>5000?5000:packets;
    a->slow+=ms>=38 || work>=340 || packets>=2750;
    if(++a->count<6)return;
    unsigned n=a->units;
    if(a->slow>=3 || a->packets>=6*2600 || a->work>=6*330 || a->wall>=6*36){
        unsigned drop=a->slow>=4 || a->packets>=6*3000?16:8;
        n=n>32+drop?n-drop:32;
    }else if(!a->slow && a->wall<=6*34 && a->work<=6*270 && a->packets<6*2200){
        n+=a->work<6*230?6:3;
        if(n>96)n=96;
    }
    *a=(Adaptive_live){.level=level,.units=n};
}
#endif
