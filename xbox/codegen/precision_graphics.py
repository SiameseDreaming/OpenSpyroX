from pathlib import Path

def install(src):
    def once(s,a,b):
        assert s.count(a)==1,a
        return s.replace(a,b)
    helper=Path('precision_graphics.inc').read_text()
    start=src.index('static void cheats_draw216(')
    at=src.index('#undef WORD216',start)
    src=src[:at]+helper+src[at:]
    src=once(src,'buf+n,0);\n    WRITE216(i32_store_default32,pos,y==82u?186u:', 'buf+n,0);\n    WRITE216(i32_store_default32,pos,y==82u?(text[0]==\'G\'?158u:186u):')
    src=once(src,'if(cheats_update216(instance,var_i0))','if(update239(instance,var_i0) || cheats_update216(instance,var_i0))')
    src=once(src,'  if(cheat_open_live){\n    cheats_draw216', '''  if(graphicsOpen_precision && WORD_PLACEHOLDER){
    draw239(instance,var_l0);
    goto var_B3;
  }
  if(cheat_open_live){
    cheats_draw216'''.replace('WORD_PLACEHOLDER','i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,*instance->w2c_GOT0x2Emem_g_nPauseMenuSubstate)==1'))
    a=src.index('    extern unsigned detail_choice_live;',src.index('void w2c_spyro_PauseMenu_Draw(w2c_spyro* instance) {'))
    b=src.index('    unsigned rumble=',a)
    cursor=next(l for l in src[a:b].splitlines() if 'int selected=' in l)
    src=src[:a]+cursor+'\n    label216(instance,var_l0,"GRAPHICS",256,185,selected==5);\n'+src[b:]
    src=once(src,'''        extern void change_detail_live(unsigned);
        change_detail_live(var_l1 & PAD_LEFT);''','''        graphicsOpen_precision=1;
        graphicsRow239=0;''')
    a=src.index('void w2c_spyro_ComposeFrameScene(w2c_spyro* instance) {')
    b=src.index('\n}',a)
    body=once(src[a:b],'  FUNC_PROLOGUE;', '  FUNC_PROLOGUE;\n  sources239(instance);')
    call='  w2c_spyro_DrawSpyroDropShadow(instance);'
    body=once(body,call,'''  {
    unsigned first239=0;
    if((graphics_precision&SHADOW_precision) && !i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,*instance->w2c_GOT0x2Emem_g_nGamestate) &&
        !i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,*instance->w2c_GOT0x2Emem_g_nDemoMode))
        first239=i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,*instance->w2c_GOT0x2Emem_g_pPrimBufferWriteCursor);
    w2c_spyro_DrawSpyroDropShadow(instance);
    if(first239)shadow239(instance,first239);
  }''')
    src=src[:a]+body+src[b:]
    return once(src,'begin_draw_native(&precision_live.motion);','begin_draw_native(&precision_live.motion);precision_live.lighting.mask=0;')
