#pragma once
/* Existing title/cinema bundles occupy 256..259. Credits swap data in
 * place and increment the page after unpack. The return card is separate. */
static inline unsigned key_travel(unsigned state,unsigned sub,unsigned mode,unsigned page){
    if(state==15 && mode<=4 && page>=1 && page<=20)return 260+page;
    if(state==1 || state==9)return 512+state;
    if(state==12 && (sub==4 || sub==5))return 524;
    return 0;
}
