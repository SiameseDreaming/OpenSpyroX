/* Subtract source RGB from the live destination. Keep destination alpha
 * and restore pbkit's default state before subsequent geometry or text. */
static void x_blend_blend(int on){
    uint32_t *p=pb_begin();
    if(!on)p=pb_push1(p,NV097_SET_BLEND_ENABLE,0);
    p=pb_push1(p,NV097_SET_COLOR_MASK,on?0x00010101u:0x01010101u);
    p=pb_push1(p,NV097_SET_BLEND_FUNC_SFACTOR,NV097_SET_BLEND_FUNC_SFACTOR_V_ONE);
    p=pb_push1(p,NV097_SET_BLEND_FUNC_DFACTOR,on?NV097_SET_BLEND_FUNC_DFACTOR_V_ONE:
                                                NV097_SET_BLEND_FUNC_DFACTOR_V_ZERO);
    p=pb_push1(p,NV097_SET_BLEND_EQUATION,on?NV097_SET_BLEND_EQUATION_V_FUNC_REVERSE_SUBTRACT:
                                            NV097_SET_BLEND_EQUATION_V_FUNC_ADD);
    if(on)p=pb_push1(p,NV097_SET_BLEND_ENABLE,1);
    pb_end(p);
}
