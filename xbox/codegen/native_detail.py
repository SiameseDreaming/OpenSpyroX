"""Keep selection, near shading and distant fade in the same depth units."""
import re

def detail216(src):
    # Override only the three checked reads in the active world renderer.
    # SetupFrameOT is the only caller that enables the override.
    token='static void x_wait_world(w2c_spyro* instance'
    if token not in src:token='void w2c_spyro_ha_RenderWorldChunks(w2c_spyro* instance'
    a=src.index(token)
    b=src.index('\n}',a)
    body=src[a:b]
    body,n=re.subn(r'^( +)(var_i[01]) = [^;\n]+\+ 2147976652u\);$',
        r'\g<0>\n\1if(lod216 && \2==32768u)\2=lod216;',body,flags=re.M)
    assert n==3,n
    def once(old,new):
        nonlocal body
        assert body.count(old)==1,old
        body=body.replace(old,new)
    # Flag 0x4000 excludes a chunk from the detail mesh. Also handle a
    # zero detail vertex count. Keep the original cutoff for these far faces.
    mark='      var_i3 = var_l9;\n      var_i4 = var_l30;\n      var_i3 -= var_i4;'
    once(mark,'''      var_i3 = (lod216>32768u && (var_l23&16384u)) ? 1792u : var_l9;
      var_i4 = var_l30;
      var_i3 -= var_i4;''')
    mark='      var_l23 = var_i0;\n      var_i0 = 11u;\n      var_i1 = var_l31;'
    once(mark,'''      var_l23 = var_i0;
      if(lod216>32768u && !i32_load8_u_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)var_l31+20u))var_l23|=16384u;
      var_i0 = 11u;
      var_i1 = var_l31;''')
    mark='      var_l7 = var_i0;\n      var_i1 = 16u;\n      var_i0 += var_i1;'
    idx=body.index('    var_L28:')
    offset=body.index(mark,idx)
    assert offset-idx<350
    body=body[:offset]+'''      if(lod216>32768u){
        unsigned flags216=i32_load16_u_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)var_i0+4u);
        unsigned has216=i32_load8_u_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)var_i0+20u);
        var_l38=((flags216&16384u)||!has216?256u:(lod216>>7))-32u;
        var_l26=0u-var_l38;
      }
'''+body[offset:]
    once('    var_B5:;\n    var_i0 = var_l7;', '''    var_B5:;
    if(lod216)world_lists_live(var_l8,var_l7);
    var_i0 = var_l7;''')
    src=src[:a]+protect216(body)+src[b:]
    a=src.index('void w2c_spyro_SetupFrameOT(w2c_spyro* instance')
    b=src.index('\n}',a)
    call='  w2c_spyro_RenderWorldChunks(instance, var_i0);'
    assert src[a:b].count(call)==1
    src=src[:a]+src[a:b].replace(call,'''  lod216=world_begin_live(var_i0);
'''+call+'''
  world_end_live(lod216);
  lod216=0;''')+src[b:]
    # Movies and the title call the world renderer directly. Collect the
    # same validated span, leaving their own far plane and lod216 intact.
    for name in ('Titlescreen_Draw','Cutscene_Draw','Credits_Draw'):
        a=src.index('void w2c_spyro_'+name+'(w2c_spyro* instance')
        b=src.index('\n}',a)
        assert src[a:b].count(call)==1
        src=src[:a]+src[a:b].replace(call,'  (void)world_begin_live(var_i0);\n'+call+'\n  world_end_live(0);')+src[b:]
    return '''static unsigned lod216;
extern unsigned world_begin_live(unsigned);
extern void world_end_live(unsigned);
extern const unsigned *world_lists_live(unsigned,unsigned);
static const unsigned *tail216;
'''+src

def protect216(body):
    # The near list starts 512 bytes before the subdivision queue. Preserve
    # its unread tail including the end marker when more than 127 chunks pass.
    start=body.index('    var_L68:')
    end=body.index('    var_B66:',start)
    section=body[start:end]
    section,n=re.subn(r'(var_i0 = var_l11;\n +var_i0 = )((?:compact216_load|i32_load_default32)\([^;]+\);\n +var_l7 = var_i0;)',
        r'\1(tail216 && var_i0>=0x80071af4u && var_i0<0x80071cf4u && !(var_i0&3u)) ? tail216[(var_i0-0x80071af4u)/4] : \2', section)
    assert n==3,n
    body=body[:start]+section+body[end:]
    body=body.replace('    if(lod216)world_lists_live(var_l8,var_l7);','    tail216=lod216?world_lists_live(var_l8,var_l7):0;')
    return body
