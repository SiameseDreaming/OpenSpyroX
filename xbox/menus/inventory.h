#pragma once
/* Inventory page motion is authored in steps of 64. Scratch sprite
 * addresses can be reused by other letters when a marker blinks. */
static inline unsigned inventoryDelta_ui(unsigned packed,int scroll){
    int x=(int8_t)packed,y=(int8_t)(packed>>8);
    if(y>8 || y< -8)return 0;
    if(x>=-8 && x<=8)return packed;
    if(scroll && x>=scroll-8 && x<=scroll+8)return packed;
    return 0;
}
