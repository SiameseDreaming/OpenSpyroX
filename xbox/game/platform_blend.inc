/* 0 = ordinary, 1 = subtractive F4, 2..5 = textured polygons, G3 or additive F4 with ABR 0..3. */
static uint32_t *x_live_factors(uint32_t *p,unsigned abr){
    uint32_t src=NV097_SET_BLEND_FUNC_SFACTOR_V_ONE;
    uint32_t dst=NV097_SET_BLEND_FUNC_DFACTOR_V_ONE;
    if(abr==0 || abr==3){
        p=pb_push1(p,NV097_SET_BLEND_COLOR,abr==0?0x80808080u:0x40404040u);
        src=NV097_SET_BLEND_FUNC_SFACTOR_V_CONSTANT_ALPHA;
        if(!abr)dst=NV097_SET_BLEND_FUNC_DFACTOR_V_ONE_MINUS_CONSTANT_ALPHA;
    }
    p=pb_push1(p,NV097_SET_COLOR_MASK,0x00010101u);
    p=pb_push1(p,NV097_SET_BLEND_FUNC_SFACTOR,src);
    p=pb_push1(p,NV097_SET_BLEND_FUNC_DFACTOR,dst);
    p=pb_push1(p,NV097_SET_BLEND_EQUATION,abr==2?
        NV097_SET_BLEND_EQUATION_V_FUNC_REVERSE_SUBTRACT:NV097_SET_BLEND_EQUATION_V_FUNC_ADD);
    p=pb_push1(p,NV097_SET_BLEND_ENABLE,1);
    return p;
}
static void x_live_untextured(unsigned abr){
    pb_end(x_live_factors(pb_begin(),abr));
}
static uint32_t *pass_words_live(uint32_t *p,unsigned abr,int stp){
    p=pb_push1(p,NV097_SET_ALPHA_FUNC,stp?0x0202u:0x0204u); /* equal / greater */
    p=pb_push1(p,NV097_SET_ALPHA_REF,128u);
    /* Manual filtered mode must also sample discrete STP values. */
    if(!stp && !x_live_point)
        p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_FILTER(0),0x01014000u);
    if(stp)p=x_live_factors(p,abr);
    return p;
}
static void x_live_pass(unsigned abr,int stp){
    pb_end(pass_words_live(pb_begin(),abr,stp));
}
static void x_live_restore(void){
    x_blend_blend(0);
    uint32_t *p=pb_begin();
    if(!x_live_point)p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_FILTER(0),0x04074000u);
    p=pb_push1(p,NV097_SET_BLEND_COLOR,0);
    p=pb_push1(p,NV097_SET_ALPHA_FUNC,0x0204u);
    p=pb_push1(p,NV097_SET_ALPHA_REF,0);
    pb_end(p);
}
