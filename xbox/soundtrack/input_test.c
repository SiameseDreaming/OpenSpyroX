#include "../game/platform_title.h"
#include "../cinematic/trigger.h"
#include "../controls/input.h"
#include <assert.h>
#include <stdio.h>

static unsigned report(TitlePad *p){
    uint8_t data[4];
    title_report(p,data);
    assert(data[0]==(p->connected?0:255) && data[1]==(p->connected?0x41:255));
    return (~(data[2]*256u+data[3]))&65535;
}

int main(void){
    unsigned drift=x_live_axes(0,12600,-13000,11000,0);
    TitlePad old={0};
    for(unsigned i=0;i<600;i++){
        title_sample(&old,1,drift|(i%2?PAD_START:PAD_CROSS),0);
        assert(report(&old)==0);
    }
    puts("PASS reproduced previous lockout for 600 samples");
    TitlePad p={0};
    unsigned held=0;
    for(unsigned mask=0;mask<=65535;mask++){
        p=(TitlePad){0};
        title_sample(&p,1,filter313j(&p,&held,mask),0);
        assert(p.released && report(&p)==0);
        title_sample(&p,1,filter313j(&p,&held,65535),0);
        assert(report(&p)==(65535^mask));
        title_sample(&p,1,filter313j(&p,&held,0),0);
        title_sample(&p,1,filter313j(&p,&held,65535),0);
        assert(report(&p)==65535);
    }
    puts("PASS all 65536 initial held masks, independent presses and rearming");
    for(int back=0;back<2;back++){
        title_sample(&p,back,filter313j(&p,&held,PAD_START),back);
        assert(!p.released && !report(&p));
        title_sample(&p,1,filter313j(&p,&held,drift|PAD_START),0);
        assert(!report(&p));
        title_sample(&p,1,filter313j(&p,&held,drift|PAD_CROSS),0);
        assert(report(&p)==PAD_CROSS);
        title_sample(&p,1,filter313j(&p,&held,drift|PAD_START),0);
        assert(report(&p)==PAD_START);
        unsigned chord=PAD_L1|PAD_TRIANGLE;
        unsigned b=filter313j(&p,&held,drift|chord);
        assert(trigger_film(1,0,b,13,0,3,p.released,0)==RUN_film);
        p.released=0;
        title_sample(&p,1,PAD_TRIANGLE,0);
        assert(!report(&p));
        title_sample(&p,1,filter313j(&p,&held,drift|PAD_START|chord),0);
        assert(!report(&p));
        title_sample(&p,1,filter313j(&p,&held,drift),0);
        title_sample(&p,1,filter313j(&p,&held,drift|PAD_START),0);
        assert(report(&p)==PAD_START);
    }
    puts("PASS Back, reconnect, drift, White+Y, held skip and fresh Start");
}
