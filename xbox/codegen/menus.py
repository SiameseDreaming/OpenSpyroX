"""Apply checked changes to the same translated game used by 309B."""
from pathlib import Path

def once(s,a,b):
    if s.count(a)!=1: raise ValueError((a,s.count(a)))
    return s.replace(a,b)

def patch(s):
    # Options only. Leave the title, main pause page and cheat panel alone.
    start=s.index('void w2c_spyro_PauseMenu_Draw(w2c_spyro* instance) {')
    end=s.index('\n}',start)
    menu=s[start:end]
    a=menu.index('  var_B5:;')
    b=menu.index('  var_B9:;',a)
    panel=menu[a:b]
    panel=once(panel,'  var_B5:;', '''  var_B5:;
  int options310 = i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,
      instance->w2c_env_memory,*instance->w2c_GOT0x2Emem_g_nPauseMenuSubstate)==1 && !graphicsOpen_precision;''')
    for old,new in [(67,55),(222,214),(206,198),(97,85)]:
        panel=panel.replace(f' = {old}u;',f' = options310?{new}u:{old}u;')
    menu=menu[:a]+panel+menu[b:]
    menu=once(menu,'352187318458ull','options310?300647710906ull:352187318458ull')
    a=menu.index('  var_B11:;')
    b=menu.index('  var_B10:;',a)
    rows=menu[a:b]
    # Baselines 96..208, including the muted labels and individual volume bars.
    for y,x in [(108,107),(124,121),(140,107),(156,147),(108,322),(124,322),(140,322),(156,322)]:
        rows=once(rows,f'{y<<32|x}ull',f'{(y-12)<<32|x}ull')
    for y in (109,125):
        rows=once(rows,f'{5120<<32|y}ull',f'{5120<<32|(y-12)}ull')
    rows=once(rows,'var_i2 = 156u;', 'var_i2 = 144u;')
    rows=once(rows,'var_i2 = 195u;', 'var_i2 = 192u;')
    rows=once(rows,'256,185,selected==5','256,176,selected==5')
    assert rows.count(',198,selected==6')==2
    rows=rows.replace(',198,selected==6',',192,selected==6')
    # The original selection chain defaults to SFX. The two additional rows
    # animate their own glyphs, so skip only that loop, not the value draws.
    rows=once(rows,'  var_L14:', '''  if(selected310==5 || selected310==6)goto var_B15;
  var_L14:''')
    rows=once(rows,'  var_B11:;','  var_B11:;\n  int selected310;')
    rows=once(rows,'    label216(instance,var_l0,"GRAPHICS"', '    selected310=selected;\n    label216(instance,var_l0,"GRAPHICS"')
    menu=menu[:a]+rows+menu[b:]
    s=s[:start]+menu+s[end:]
    # Both HUD and inventory share this nine-frame strip. The Xbox draws
    # through texel centres, so use the last included row, not the next tile.
    a=s.index('void w2c_spyro_EmitTexturedQuad(w2c_spyro* instance,')
    b=s.index('\n}',a)
    quad=once(s[a:b],'  FUNC_PROLOGUE;', '''  FUNC_PROLOGUE;
  unsigned eggBase310=*instance->w2c_GOT0x2Emem_g_anHudFrameCycleBlock+1324u;
  unsigned egg310=(var_p1-eggBase310<9u*8u && !((var_p1-eggBase310)&7u));''')
    for off in (29,37):
        quad=once(quad,f'+ {off}u, var_i1);',f'+ {off}u, var_i1-(egg310 && var_i2>1));')
    s=s[:a]+quad+s[b:]
    s=once(s,'static unsigned graphicsOpen_precision,graphicsRow239;', '''static unsigned graphicsOpen_precision,graphicsRow239;
extern unsigned enabled_world,linear_camera,fog_model;
#include "menus/options.h"''')
    s=once(s,'graphicsRow239=(graphicsRow239+((edge&PAD_UP)?4:1))%5;', '''unsigned count=enabled_world?4:5;
            graphicsRow239=(graphicsRow239+((edge&PAD_UP)?count-1:1))%count;''')
    s=once(s,'        if(!graphicsRow239){','''        if(enabled_world){
            if(graphicsRow239==3 && !(edge&PAD_CROSS))return 1;
            nativeOption_ui(graphicsRow239,edge);
        }else if(!graphicsRow239){''')
    s=once(s,'    label216(instance,frame,"GRAPHICS",256,82,0);','''    label216(instance,frame,"GRAPHICS",256,82,0);
    if(enabled_world){
        const char *names[]={"WORLD FILTER","DISTANCE FOG","SOFT SHADOW"};
        const char *values[]={linear_camera?"LINEAR":"POINT",fog_model?"ON":"OFF",
                              (graphics_precision&SHADOW_precision)?"ON":"OFF"};
        for(unsigned j=0;j<3;j++){
            label216(instance,frame,names[j],195,116+23*j,j==graphicsRow239);
            label216(instance,frame,values[j],364,116+23*j,j==graphicsRow239);
        }
        label216(instance,frame,"DONE",256,190,graphicsRow239==3);
        return;
    }''')
    return s

if __name__=='__main__':
    output=Path('host-build/menu_worker.c')
    data=patch(Path('host-build/input_worker.c').read_text())
    if not output.exists() or output.read_text()!=data:output.write_text(data)
