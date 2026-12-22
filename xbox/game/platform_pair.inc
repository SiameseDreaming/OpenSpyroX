/* At most 34 dwords. Same two complete passes, no cross-polygon reordering.
 * Leave the common restore sequence at the call site. */
static int pair_local_window(unsigned first,unsigned end,unsigned abr){
    if(end<=first || end-first>X_gpu_MAX_DRAW || (end-first)%3 || abr>3)return 0;
    unsigned range=MASK(NV097_DRAW_ARRAYS_COUNT,end-first-1)|
                   MASK(NV097_DRAW_ARRAYS_START_INDEX,first);
    uint32_t *p=pb_begin();
    for(int stp=0;stp<=1;stp++){
        p=pass_words_live(p,abr,stp);
        p=pb_push1(p,NV097_SET_BEGIN_END,NV097_SET_BEGIN_END_OP_TRIANGLES);
        p=pb_push1(p,0x40000000u|NV097_DRAW_ARRAYS,range);
        p=pb_push1(p,NV097_SET_BEGIN_END,NV097_SET_BEGIN_END_OP_END);
    }
    pb_end(p);
    return 1;
}
