/* Worker before GamestateUpdate. Only a fresh, save-disabled Artisans
 * session may use the two position fixtures. The game's actor owns entry. */
enum { RUN_route=210, SETTLE_route=30, CAP_route=4*RUN_route };
static struct {
    unsigned selected,steps,play,placed,approach,dialog,phase,tick,done,error,actor;
} benchmarkRoute;
static unsigned talker_route(void){
    unsigned a=title_word(0x80075828u);
    for(unsigned i=0;i<1024;i++,a+=88){
        if(a<0x80010000u || a>0x801fffa8u || (a&3))break;
        if((title_word(a+72)&255)==255)break;
        if((title_word(a+52)>>16)==187 && title_word(a+12)==67082 &&
           title_word(a+16)==107397 && title_word(a+20)==4015 &&
           ((title_word(a+68)>>16)&255)==192)return a;
    }
    return 0;
}
static void place_route(unsigned y){
    put_live(0x80078a58u,67082);
    put_live(0x80078a5cu,y);
    put_live(0x80078a60u,4400);
    unsigned rot=title_word(0x80078a64u);
    put_live(0x80078a64u,(rot&0xff00ffffu)|(64u<<16));
}
static unsigned before_route(void){
    benchmarkRoute.phase=0;
    if(benchmarkRoute.done || benchmarkRoute.error)return 0;
    if(++benchmarkRoute.steps>1800){benchmarkRoute.error=1;return 0;}
    unsigned state=title_word(0x800757d8u);
    if(title_word(0x80075714u) || title_word(0x8007596cu)!=10 ||
       (int32_t)title_word(0x80075864u)>=0){
        if(benchmarkRoute.play)benchmarkRoute.error=2;
        return 0;
    }
    if(benchmarkRoute.play<60 || benchmarkRoute.play>=60+2*RUN_route)digital_live(0);
    if(!state && !benchmarkRoute.dialog){
        unsigned n=benchmarkRoute.play++;
        if(n<60)return 0;
        n-=60;
        if(n<2*RUN_route){
            benchmarkRoute.phase=1+n/RUN_route;
            benchmarkRoute.tick=n%RUN_route;
            unsigned t=benchmarkRoute.tick%70;
            if(t>=5 && t<30)digital_live(PAD_L2);
            else if(t>=35 && t<60)digital_live(PAD_R2);else digital_live(0);
            return 0;
        }
        n-=2*RUN_route;
        if(n==20){
            benchmarkRoute.actor=talker_route();
            if(!benchmarkRoute.actor){benchmarkRoute.error=3;return 0;}
            place_route(102597);
        }
        if(n>=38 && !benchmarkRoute.placed && title_word(0x80078ad0u)==0){
            if(!benchmarkRoute.actor || talker_route()!=benchmarkRoute.actor ||
               (title_word(benchmarkRoute.actor+72)&255)!=1){benchmarkRoute.error=4;return 0;}
            place_route(105997);benchmarkRoute.placed=1;
        }
        if(n>260)benchmarkRoute.error=5;
        return 0;
    }
    if(state!=12 || !benchmarkRoute.placed){benchmarkRoute.error=6;return 0;}
    unsigned sub=title_word(0x800777e8u);
    if(!sub && !benchmarkRoute.dialog){++benchmarkRoute.approach;return 0;}
    if(sub!=1 || !benchmarkRoute.approach){benchmarkRoute.error=7;return 0;}
    if(benchmarkRoute.dialog==2*RUN_route){benchmarkRoute.done=1;return 0;}
    benchmarkRoute.phase=3+benchmarkRoute.dialog/RUN_route;
    benchmarkRoute.tick=benchmarkRoute.dialog++%RUN_route;
    return 0;
}
