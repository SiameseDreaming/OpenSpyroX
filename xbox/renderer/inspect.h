#pragma once
// Artisans pickup locations taken from the live level snapshot, slots 8 and 27.
// Hold yaw fixed while translating so highlights can be inspected against edges.
static unsigned inspect_sample(unsigned key,int *xyz){
    const int targets[2][3]={{80732,61082,6989},{105380,33608,6144}};
    unsigned which=(key>>6)&1,t=key&63;
    int x=t<24?((int)t-12)*24:0,z=t>=24 && t<48?((int)t-36)*12:0;
    xyz[0]=targets[which][0]+x;
    xyz[1]=targets[which][1]-1152;
    xyz[2]=targets[which][2]+424+z;
    return which?27:8;
}
