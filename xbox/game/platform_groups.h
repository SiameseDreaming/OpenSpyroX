#pragma once
/* After a whole-frame atlas miss, aim for one group per rotating GPU
 * page. Two groups keep the same half on the same page next frame.
 * Large captures and spills keep the original bounded streaming policy. */
static inline unsigned group_live(unsigned count,unsigned first,int balanced){
    unsigned left=count-first;
    if(balanced && count>2048 && count<=4096)
        return first?left:count/2;
    if(left>1024)return 1024;
    return first?left:left/2;
}
