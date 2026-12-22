#pragma once
#include <stdint.h>
#include "budget_budget.h"
#include "platform_card.h"
#include "../../build/upstream/include/pad_buttons.h"
#include "platform_session.h"
/* Count queries and waits independently of the per-wait bound. */
#undef XBOX_sync_MAX_TOTAL_CALLS
#define XBOX_sync_MAX_TOTAL_CALLS 10000u
/* Both threads change ownership through the existing park/resume semaphore. */
typedef struct {
    uint32_t active,connected,buttons,reports,start_reports,edges,previous,released;
    unsigned resume_cross,resume_count;
} TitlePad;
extern TitlePad title_pad;
#undef XBOX_sync_MAX_WAITED_VBLANKS
#define XBOX_sync_MAX_WAITED_VBLANKS (title_pad.active ? 0u : 900u)

/* The linked wasm2c Psyz_PadsGet copies port zero from memory_base+7920.
 * Only the digital pad header and buttons are meaningful for ID 0x41. */
#define TITLE_PORT_OFFSET 7920u
static inline void title_report(TitlePad *p,uint8_t *dst){
    unsigned mask=p->connected?p->buttons:0;
    unsigned pressed=!!(mask&PAD_START);
    dst[0]=p->connected?0:0xff;
    dst[1]=p->connected?0x41:0xff;
    dst[2]=(uint8_t)~(mask>>8);
    dst[3]=(uint8_t)~mask;
    ++p->reports;
    p->start_reports+=pressed;
    p->edges+=pressed && !p->previous;
    p->previous=pressed;
}

/* Consume the arming press and require another release after a reboot chord. */
static inline unsigned x_live_axes(unsigned mask,int x,int y,int lt,int rt){
    if(!(mask&PAD_DPAD)){
        if(x < -12000)mask|=PAD_LEFT;
        if(x > 12000)mask|=PAD_RIGHT;
        if(y < -12000)mask|=PAD_UP;
        if(y > 12000)mask|=PAD_DOWN;
    }
    if(lt>10000)mask|=PAD_L2;
    if(rt>10000)mask|=PAD_R2;
    return mask;
}

static inline void title_sample(TitlePad *p,int connected,unsigned buttons,int back){
    p->connected=!!connected;
    if(!connected || back)p->released=0;
    else if(!buttons)p->released=1;
    if(!connected || !(buttons&PAD_CROSS))p->resume_cross=0;
    if(p->resume_cross)buttons&=~PAD_CROSS;
    p->buttons=p->released?buttons:0;
}
