
static inline void flat_pause(unsigned *r,unsigned word_count,unsigned guest_addr){
    if(((r[5]==0x20u && word_count==4u) || (r[5]==0x2au && word_count==5u))
       && precision_live.ready && precision_live.base){
        unsigned off=guest_addr-precision_live.base;
        if(off<262144 && !(off&3)){
            unsigned layer=precision_live.ot[off>>2];
            unsigned pickup=layer==SPRITE_pacing && (precision_live.sky_depth[off>>2]&0xffc0u)==8192u;
            if(pickup && r[5]==0x2au){
                x_live_expand_f4(r+20);
                r[20]|=0x02000000u;
                r[4]=8;r[5]=0x3a;
            }else if(r[5]==0x20u && (pickup || (layer>=PRIMARY_live && layer<=PLAYER_live))){
                x_live_expand_f3(r+20);
                r[20]&=~0x02000000u;
                r[4]=6;r[5]=0x30;
            }
        }
    }
}
