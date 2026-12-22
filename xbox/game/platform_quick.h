#pragma once
/* A separate UI cursor lives only before the guest thread starts. Releasing
 * the dashboard launch button is required before A can confirm. */
typedef struct { unsigned index,previous,armed,tour,actions,paired,stress,suite; } Quick_live;
static inline int quick_live(Quick_live *p,unsigned input,int connected,unsigned *target){
    *target=0;
    if(!connected){p->previous=p->armed=0;return 1;}
    unsigned edge=input&~p->previous;
    p->previous=input;
    if(!p->armed){
        if(!input)p->armed=1;
        return 1;
    }
    if(edge&PAD_CIRCLE)return 0;
    if((edge&PAD_START) && input==PAD_START){p->suite=2;return 0;}
    if((edge&PAD_SQUARE) && !(input&(PAD_L1|PAD_R1|PAD_START))){
        p->paired=p->actions=1;*target=10;return 0;
    }
    if((edge&PAD_TRIANGLE) && !(input&PAD_L1)){
        p->stress=1;*target=10;return 0;
    }
    if(edge&PAD_TRIANGLE){p->tour=2;p->actions=1;*target=41;return 0;}
    if((edge&PAD_START) && !(input&(PAD_SQUARE|PAD_L1))){p->suite=p->actions=1;*target=11;return 0;}
    if((edge&PAD_START) && !(edge&PAD_SQUARE)){p->actions=1;*target=11;return 0;}
    if(edge&PAD_SQUARE){p->actions=1;p->tour=(input&PAD_START)?3:(input&PAD_L1)?1:4;*target=10;return 0;}
    if(edge&PAD_CROSS){
        *target=destination_live(p->index);
        return 0;
    }
    if(edge&PAD_LEFT)p->index=(p->index+34)%35;
    else if(edge&PAD_RIGHT)p->index=(p->index+1)%35;
    else if(edge&(PAD_UP|PAD_DOWN)){
        unsigned world=(p->index/6+(edge&PAD_DOWN?1:5))%6;
        unsigned slot=p->index%6;
        p->index=world*6+(world==5 && slot==5?4:slot);
    }
    return 1;
}
