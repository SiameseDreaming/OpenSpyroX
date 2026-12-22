#pragma once
typedef struct {int16_t d[3];} Step_pause;
typedef struct {unsigned actor;int xyz[3];} Receiver_pause;
static Receiver_pause receivers_pause[2][256];
static unsigned receiverBank_pause,receiverLevel_pause;
static Step_pause step_pause,steps_pause[512];
static void beginShadows_pause(unsigned level){
    receiverBank_pause^=1;
    memset(receivers_pause[receiverBank_pause],0,sizeof receivers_pause[0]);
    if(receiverLevel_pause!=level)memset(receivers_pause[!receiverBank_pause],0,sizeof receivers_pause[0]);
    receiverLevel_pause=level;
    step_pause=(Step_pause){0};
}
void receiver_pause(unsigned actor,unsigned x,unsigned y,unsigned floor){
    step_pause=(Step_pause){0};
    if(!enabled_world || !actor || !floor)return;
    Receiver_pause cur={actor,{(int)x>>2,(int)y>>2,(int)floor}};
    unsigned start=(actor*2654435761u)>>24;
    for(unsigned j=0;j<8;j++){
        Receiver_pause *a=&receivers_pause[receiverBank_pause][(start+j)&255];
        if(!a->actor || a->actor==actor){*a=cur;break;}
    }
    for(unsigned j=0;j<8;j++){
        Receiver_pause *a=&receivers_pause[!receiverBank_pause][(start+j)&255];
        if(!a->actor)break;
        if(a->actor!=actor)continue;
        Step_pause s;
        for(unsigned i=0;i<3;i++){
            int delta=cur.xyz[i]-a->xyz[i];
            if(delta < -256 || delta>256)return;
            s.d[i]=delta;
        }
        step_pause=s;break;
    }
}
void receiverStep_pause(unsigned tag,uint16_t *out){
    unsigned index=(tag&32767)-1;
    if(index<shadowCount_world)memcpy(out,steps_pause[index].d,6);
}
