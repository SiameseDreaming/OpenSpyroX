#pragma once
#include "../../build/upstream/include/pad_buttons.h"
typedef struct {
    unsigned late,active,done,error,ticks,level,state,visits,returns,rides,flights,bosses,endings,credits,loads;
    unsigned visited[35],completed[35];
} Campaign_campaign;
extern Campaign_campaign campaignState;
unsigned tickCampaign_campaign(void *vm);
static inline int selectCampaign_campaign(unsigned keys,int connected,int rt){
    return connected && !rt && keys==(PAD_L1|PAD_R1|PAD_CIRCLE);
}
