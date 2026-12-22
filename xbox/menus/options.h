/* Same left/right and confirm semantics as the classic Graphics page. */
static void nativeOption_ui(unsigned row,unsigned edge){
    if(row==3){graphicsOpen_precision=0;return;}
    unsigned value=row==0?linear_camera:row==1?fog_model:!!(graphics_precision&SHADOW_precision);
    value=(edge&PAD_LEFT)?0:(edge&PAD_RIGHT)?1:!value;
    if(row==0)linear_camera=value;
    else if(row==1)fog_model=value;
    else if(row==2)graphics_precision=(graphics_precision&~SHADOW_precision)|(value?SHADOW_precision:0);
}
