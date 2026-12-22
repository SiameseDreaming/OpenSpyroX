#pragma once
static inline int cleanMenu_pause(unsigned state,unsigned frames){
    return !frames && (state==2 || state==3 || state==7);
}
static inline int world_world(unsigned level,unsigned state,unsigned sub,unsigned demo,unsigned chunks){
    if(level<10 || level>64 || level%10>5 || demo || !chunks || chunks>255)return 0;
    return state==0 || state==8 || state==9 || state==11 ||
           (state==12 && (sub<4 || (sub>=5 && sub<=7)));
}
