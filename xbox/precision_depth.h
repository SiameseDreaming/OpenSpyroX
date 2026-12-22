#pragma once
/* Packet-local reconstruction for rectangular terrain patches only.
 * Opposite corners of a parallelogram have equal sums in camera space.
 * Check the proposed Z against both screen coordinates and both UV axes.
 * Keep clipped, skinny, saturated or extremely foreshortened faces affine. */
static inline unsigned recover_frame(const void *wire,uint16_t z[4]){
    unsigned k=!z[0]?0:!z[1]?1:!z[2]?2:3;
    if(z[k])return 0;
    unsigned a=k^1,b=k^2,c=k^3;
    int za=z[a],zb=z[b],zc=z[c],guess=za+zb-zc;
    if(za<171 || zb<171 || zc<171 || guess<171 || guess>=65535)return 0;
    int low=za<zb?za:zb,high=za>zb?za:zb;
    if(zc<low)low=zc;
    if(zc>high)high=zc;
    if(guess<low)low=guess;
    if(guess>high)high=guess;
    if(high>low*2)return 0;
    unsigned pos[4],uv[4];
    for(unsigned i=0;i<4;i++){
        pos[i]=xy_view(wire,1+3*i);
        uv[i]=xy_view(wire,2+3*i);
    }
    int ax=(int16_t)pos[a]-(int16_t)pos[k],bx=(int16_t)pos[b]-(int16_t)pos[k];
    int ay=(int16_t)(pos[a]>>16)-(int16_t)(pos[k]>>16);
    int by=(int16_t)(pos[b]>>16)-(int16_t)(pos[k]>>16);
    for(unsigned i=0;i<4;i++){
        if(!point_key_live(pos[i]))return 0;
    }
    int area=ax*by-ay*bx;
    if(area>-64 && area<64)return 0;
    for(unsigned i=0;i<2;i++){
        unsigned h=8*i;
        if(((uv[a]>>h)&255)+((uv[b]>>h)&255)!=((uv[c]>>h)&255)+((uv[k]>>h)&255))return 0;
        int error=za*(int16_t)(pos[a]>>(2*h))+zb*(int16_t)(pos[b]>>(2*h))
                 -zc*(int16_t)(pos[c]>>(2*h))-guess*(int16_t)(pos[k]>>(2*h));
        if(error>guess || error< -guess)return 0;
    }
    z[k]=(uint16_t)guess;
    return 1;
}
