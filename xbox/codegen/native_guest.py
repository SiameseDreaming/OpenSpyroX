"""Generate checked guest paths for Xbox."""
from pathlib import Path
import re

source=Path('host-build/guest_world.c').read_text()
source=source.replace('#include "world_world.h"', '#include "native_world.h"')
assert source.count('#include "native_world.h"')==1
# Restrict the label change to the final text call in the fairy's menu.
# The original 32-byte stack frame has size/position at 8..31. Scratch
# bytes 0..7 are free at this call. BuildTextSprites consumes them now.
a=source.index('\nvoid w2c_spyro_SaveLoadMenu_Draw(w2c_spyro* instance) {')
b=source.index('\n}',a)
menu=source[a:b]
assert 'var_i1 = 32u;\n  var_i0 -= var_i1;\n  var_l0 = var_i0;' in menu
assert menu.count('g_szUiSlot1')==menu.count('g_szUiSlot2')==1
start=menu.index('  var_i0 = var_l0;\n  var_i1 = 230u;\n  var_i2 = (*instance->w2c_GOT0x2Emem_g_nSaveMenuXOffset);')
end=menu.index('  var_i1 = var_l0;\n  var_i2 = 20u;',start)
assert 'g_nSaveSlotSelected' in menu[start:end] and 'g_szUiSlot2' in menu[start:end]
assert '  var_B1:;\n  w2c_spyro_BuildRenderEntityLists(instance);' in menu[end:]
label="""  /* Xbox fairy label begin */
  var_i3 = i32_load_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory,
      (u64)*instance->w2c_GOT0x2Emem_g_nSaveSlotIndex);
  if (var_i3 >= 3u) goto var_B1;
  var_i2 = i32_load_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory,
      (u64)*instance->w2c_GOT0x2Emem_g_nSaveMenuXOffset);
  i32_store_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, (u64)var_l0+20u, var_i2+48u);
  i32_store_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, (u64)var_l0, 0x45564153u); /* SAVE */
  i32_store_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, (u64)var_l0+4u, 0x3120u+(var_i3<<8));
  var_i0 = var_l0;
"""
source=source[:a]+menu[:start]+label+menu[end:]+source[b:]
print('PASS fairy save label uses selected game index')
# Keep the guest's command completion and MemCardSync storage. Redirect
# only this build's six public card entry points, leaving all file imports
# read-only. Benchmarks and direct level boots retain the absent adapter.
sync=source.split('\nu32 w2c_spyro_MemCardSync(')[1].split('\n}')[0]
assert sync.count('8852u;')==2 and sync.count('982212u;')==1
for op,func,arity in [(1,'RunMemCardInfoOp',1),(2,'MemCardLoad',1),
                       (3,'MemCardRead',5),(4,'MemCardWrite',5),
                       (5,'MemCardCreateFile',3),(6,'MemCardFormat',1)]:
    prefix='\n'+('void' if op<5 else 'u32')+' w2c_spyro_'+func+'(w2c_spyro* instance, '
    a=source.index(prefix)
    b=source.index('\n}',a)
    body=source[a:b]
    assert body.count('FUNC_PROLOGUE;')==1 and body.split('{')[0].count('u32 var_p')==arity
    args=','.join([f'var_p{i}' if i<arity else '0' for i in range(5)])
    hook=f"""FUNC_PROLOGUE;
  extern unsigned save_enabled_live;
  extern u32 save_call_live(u32,u32,u32,u32,u32,u32);
  if(save_enabled_live){{
    u32 result216=save_call_live({op},{args});
"""
    if op<5:
        assert '8852u;' in body and '982212u;' in body
        for off,val in [(982212,'result216'),(8852,str(op)+'u')]:
            hook+=f"""    i32_store_default32(instance->w2c_env_memory->data,instance->w2c_env_memory->size,
        instance->w2c_env_memory,(u64)(*instance->w2c_env_0x5F_memory_base+{off}u),{val});
"""
    hook+='    FUNC_EPILOGUE; return'+(';' if op<5 else ' result216;')+'\n  }'
    source=source[:a]+body.replace('FUNC_PROLOGUE;',hook)+source[b:]
print('PASS six Xbox save operations with original guest MemCardSync')
name='w2c_spyro_ha_EmitActorDrawList'
start=source.index('\nvoid '+name+'(')
end=source.index('\n}',start)+2
body=source[start:end]
access=r'\b(i32_\w+)_default32\('
ops=re.findall(access,body)
assert len(ops)==body.count('_default32(')==321
assert all(re.search(r'X107_DEFINE_(LOAD|STORE)\(x107_'+op+',',source) for op in set(ops))
assert body.count('FUNC_PROLOGUE;')==body.count('FUNC_EPILOGUE;')==1
fast=re.sub(access,r'x107_\1_default32(',body).replace('void '+name,'static void x216_actors')
assert fast.replace('static void x216_actors','void '+name).replace('x107_i32_','i32_')==body
# Actor model dumps and gem surveys were development-only probes.
entry=body.replace('  FUNC_PROLOGUE;', """  if(x_wait_fast){
    x216_actors(instance,var_p0,var_p1);
    return;
  }
  FUNC_PROLOGUE;""")
result=source[:start]+fast+entry+source[end:]
# DrawOTag calls the enqueue trampoline indirectly. Specialize its linked
# list reads and the actual packet dispatcher's checked 32-bit accesses.
for routine,signature,count in [('ha_RasterizeSpritePrimQueue','void',286),('GPU_EnqueueTrampoline','u32',3),('DispatchPackets','void',12),('ha_EmitSkyMesh','void',159),('ha_EmitSkyMeshFogged','void',160),('ha_LinkOTPrimitives','void',91),('ha_BuildActorDrawList','void',150),('ha_BuildSecondaryActorDrawList','void',153)]:
    symbol='w2c_spyro_'+routine
    start=result.index('\n'+signature+' '+symbol+'(')
    end=result.index('\n}',start)+2
    body=result[start:end]
    ops=re.findall(access,body)
    assert len(ops)==count and body.count('FUNC_PROLOGUE;')==1
    assert all('x107_'+op+',' in source for op in ops)
    fastname='x216_'+routine
    clone=re.sub(access,r'x107_\1_default32(',body).replace(signature+' '+symbol,'static '+signature+' '+fastname)
    assert clone.replace('static '+signature+' '+fastname,signature+' '+symbol).replace('x107_i32_','i32_')==body
    invoke=fastname+'(instance,var_p0,var_p1);'
    action='return '+invoke if signature=='u32' else invoke+' return;'
    entry=body.replace('  FUNC_PROLOGUE;', '  if(x_wait_fast){'+action+'}\n  FUNC_PROLOGUE;')
    result=result[:start]+clone+entry+result[end:]
print('PASS ordering table traversal and packet dispatch, 15 checked access sites, intact loop and call order')
# Reuse the generated pad callback and BIOS copies, including checked memory
# and indirect call validation. Dispatch one kernel IRQ after the copies without a video wait.
sync=result.split('u32 w2c_spyro_VSync(w2c_spyro* instance, u32 var_p0) {')[1].split('\n}')[0]
prefix=sync[:sync.index('  w2c_spyro_Psyz_KernelPoll')]
start=sync.index('  var_i0 = var_l1;',sync.index('  var_l2 = var_i0;'))
pads=sync[start:sync.index('  var_B5:;')+len('  var_B5:;')]
assert pads.count('CALL_INDIRECT')==1 and pads.count('w2c_env_Psyz_PadsPoll')==2
assert 'KernelVBlank' not in pads and 'VideoVSync' not in pads
helper='''extern int x_live_take_pad_update(void);
static void x216_deliver_pad(w2c_spyro* instance) {'''+prefix+'''
  u32 var_p0 = 0;
  var_l1 = (*instance->w2c_env_0x5F_memory_base);
'''+pads+'''
  w2c_spyro_Psyz_KernelVBlank(instance);
  FUNC_EPILOGUE;
}
'''
mark='u32 w2c_spyro_VSync(w2c_spyro* instance, u32 var_p0) {'
call='  w2c_env_Draw_DisplayArea(instance->w2c_env_instance, var_i0, var_i1);'
assert result.count(call)==1
result=result.replace(mark,helper+mark).replace(call,call+'\n  if (x_live_take_pad_update()) x216_deliver_pad(instance);')
# At update entry the game consumes at least two physics slots, even
# when the previous draw produced just one controller sample.
update='    w2c_spyro_GamestateUpdate(instance);'
assert result.count(update)==1
result=result.replace(update, '    extern void x_live_prepare_input(void);\n    x_live_prepare_input();\n'+update)
# Sample only the two real game frame environments after the checked copy.
start=result.index('\nu32 w2c_spyro_PutDrawEnv(')
end=result.index('\n}',start)
mark='  memory_copy(instance->w2c_env_memory, instance->w2c_env_memory, var_i0, var_i1, var_i2);'
assert result[start:end].count(mark)==1
pos=result.index(mark,start)+len(mark)
result=result[:pos]+"""
  if (var_p0 == *instance->w2c_GOT0x2Emem_g_FrameDrawEnv0 ||
      var_p0 == *instance->w2c_GOT0x2Emem_g_FrameDrawEnv1) {
    extern void x_live_background(u32);
    x_live_background(i32_load_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size,
                                       instance->w2c_env_memory, (u64)var_p0 + 24u));
  }
"""+result[pos:]
print('PASS checked sky variants (319 sites) and frame DRAWENV hook')
# Preserve the CD call, recording its returned stereo frames for native replay.
cd="    var_i1 = w2c_spyro_Psyz_CdPullSamples(instance, var_i1, var_i2);"
assert result.count(cd)==1
assert 'var_i2 = 543940u;' in result and 'var_i1 = 167672u;' in result
result=result.replace(cd,"""    {
      extern void x_live_cd_record(u32,u32,u32);
      u32 dst216=var_i1;
      var_i1 = w2c_spyro_Psyz_CdPullSamples(instance, var_i1, var_i2);
      x_live_cd_record(dst216,var_i2,var_i1);
    }""")
print('PASS 91 specialized, one unchanged 64-bit checked ordering table sites and CD refill observation')
result+="""
u32 x_live_guest_cd(w2c_spyro *vm,u32 addr,u32 n){
    return w2c_spyro_Psyz_CdPullSamples(vm,addr,n);
}
"""
# Keep the generated bounds checks and scalar fallback. Inline the 143
# typed accesses within CD/XA only, preserving the original mixer and I/O.
start=result.index('#define X107_DEFINE_LOAD(')
end=result.index('X107_DEFINE_LOAD(x107_i64_load32_s',start)
defs=result[start:end].replace('X107_', 'X216CD_').replace('x_wait_checked','xbox_direct_scalar_checked').replace('x107_', 'xcd216_')
assert defs.count('noinline')==2 and defs.count('xbox_direct_scalar_checked')==2
result=result[:start]+defs.replace('noinline','always_inline')+result[start:]
for routine,n in [('Psyz_CdPullSamples',58),('xa_advance_input',85)]:
    start=result.index(' w2c_spyro_'+routine+'(w2c_spyro* instance')
    end=result.index('\n}',start)
    b=result[start:end]
    assert len(re.findall(access,b))==n
    c=re.sub(access,r'xcd216_\1_default32(',b)
    assert c.replace('xcd216_','')==b
    result=result[:start]+c+result[end:]
# Preserve the original path math, branch thresholds and button checks.
start=result.index('\nvoid w2c_spyro_Titlescreen_Update(')
end=result.index('  var_i1 = 1099u;',start)
mark='  var_i2 = 2u;\n  var_i1 += var_i2;'
assert result[start:end].count(mark)==1 and 'g_pPathTableHead' in result[start:end]
result=result[:start]+result[start:end].replace(mark,'''  extern u32 x_live_title_delta(u32);
  var_i2 = x_live_title_delta(var_i1);
  var_i1 += var_i2;''')+result[end:]
result=result.replace(update,'    extern void x_live_prepare_scene(void);\n    x_live_prepare_scene();\n'+update)
print('PASS fixed title path hook, scene timing and 143 checked CD/XA memory sites')
# Inline the checked scratch route in actor emission and OT traversal.
start=result.index('#define X107_DEFINE_LOAD(')
end=result.index('X107_DEFINE_LOAD(x107_i64_load32_s',start)
defs=result[start:end].replace('X107_', 'X216HOT_').replace('x_wait_checked','x_live_hot').replace('x107_', 'xhot216_')
assert defs.count('noinline')==2 and defs.count('x_live_hot')==2
hot=defs.replace('noinline','always_inline')
ot=hot.replace('X216HOT_', 'X216OT_').replace('xhot216_', 'xot216_').replace('x_live_hot','x_live_ot')
assert ot.count('x_live_ot')==2
result=result[:start]+hot+ot+result[start:]
for routine,n in [('ha_RasterizeSpritePrimQueue',286),('actors',321),('ha_BuildActorDrawList',150),('ha_BuildSecondaryActorDrawList',153),('ha_LinkOTPrimitives',91),('DispatchPackets',12),('GPU_EnqueueTrampoline',3)]:
    start=result.index(' x216_'+routine+'(w2c_spyro* instance')
    end=result.index('\n}',start)
    b=result[start:end]
    assert b.count('x107_i32_')==n
    prefix='xot216_i32_' if routine in ('ha_LinkOTPrimitives','DispatchPackets','GPU_EnqueueTrampoline') else 'xhot216_i32_'
    result=result[:start]+b.replace('x107_i32_',prefix)+result[end:]
print('PASS 730 actor and ordering table accesses with checked scratch route')
call='  w2c_spyro_ha_RasterizeSpyroModel(instance, var_i0, var_i1);'
assert result.count(call)==1
start=result.index('static void x_wait_world(w2c_spyro* instance')
end=result.index('\n}',start)
body=result[start:end]
assert body.count('x107_i32_')==1442
result=result[:start]+body.replace('x107_i32_', 'xhot216_i32_')+result[end:]
# Pause dispatch is separate from the ordinary inventory cheat menu.
mark='  w2c_spyro_PauseMenu_Update(instance);'
assert result.count(mark)==1 and result.count('  w2c_spyro_HandleLevelSelectInput(instance);')==1
result=result.replace(mark,"""  extern int x_live_warp_begin(void);
  extern void x_live_warp_end(void);
  if(x_live_warp_begin()){
    w2c_spyro_HandleLevelSelectInput(instance);
    x_live_warp_end();
  }else w2c_spyro_PauseMenu_Update(instance);""")
print('PASS world geometry 1442 checked sites and paused level-select dispatch')
from native_gte import specialize
result=specialize(result)
for name,count in [('EmitSecondaryActorPrimitives',389),('RasterizeSpyroModel',487)]:
    start=result.index('\nvoid w2c_spyro_ha_'+name+'(')
    end=result.index('\n}',start)+2
    body=result[start:end]
    assert len(re.findall(access,body))==body.count('_default32(')==count
    assert all('x107_'+op+',' in source for op in re.findall(access,body))
    fast=re.sub(access,r'xhot216_\1_default32(',body)
    assert fast.replace('xhot216_','')==body
    fast=fast.replace('void w2c_spyro_ha_'+name,'static void x216_'+name,1)
    dispatch=body.replace('  FUNC_PROLOGUE;',f'  if(x_wait_fast){{x216_{name}(instance,var_p0,var_p1);return;}}\n  FUNC_PROLOGUE;',1)
    assert dispatch!=body
    result=result[:start]+fast+dispatch+result[end:]
print('PASS RTPT and NCLIP guards plus 876 specialized model and secondary accesses')
# Observe producer cursor ranges and the shim's PS1 to PsyZ packet copies.
for func,layer in [('RenderWorldChunks',1),('EmitActorDrawList',2),('EmitSecondaryActorPrimitives',2),('RasterizeSpyroModel',4),('DrawPortalsAndSky',8),('Shim_DrawOTag',0)]:
    a=result.index('\nvoid w2c_spyro_'+func+'(')
    b=result.index('\n}',a)
    body=result[a:b]
    assert body.count('FUNC_PROLOGUE;')==body.count('FUNC_EPILOGUE;')==1
    begin='extern unsigned dbg_layers_live;'
    if layer:
        begin+=' extern u32 dbg_cursor_live(void); extern void dbg_mark_live(u32,u32); u32 start_live=dbg_layers_live?dbg_cursor_live():0;'
        end=f'if(start_live)dbg_mark_live(start_live,{layer});'
    else:
        begin+=' extern void dbg_copy_live(u32,u32,u32,u32); extern void dbg_end_live(void);'
        mark='    var_i0 = var_l7;\n    var_i0 = !(var_i0);'
        assert body.count(mark)==1 and 'var_l12 = var_i0;' in body and '720064u;' in body
        body=body.replace(mark,'    if(dbg_layers_live)dbg_copy_live(var_l2,var_l12,var_l5,var_l7);\n'+mark)
        end='if(dbg_layers_live)dbg_end_live();'
    body=body.replace('FUNC_PROLOGUE;', 'FUNC_PROLOGUE; '+begin).replace('FUNC_EPILOGUE;',end+' FUNC_EPILOGUE;')
    result=result[:a]+body+result[b:]
# Single-stage benchmark gates. Never bypass scene setup, actor-list
# construction, portal state changes, update logic or OT chain validation.
for name,mode in [('RenderWorldChunks',1),('EmitActorDrawList',2),('EmitSecondaryActorPrimitives',2),('EmitSkyMesh',3)]:
    a=result.index('\nvoid w2c_spyro_'+name+'(')
    b=result.index('\n}',a)
    body=result[a:b]
    assert body.count('FUNC_PROLOGUE;')==body.count('FUNC_EPILOGUE;')==1
    gate=f' extern unsigned trial_live; extern int omit_live(unsigned); if(trial_live=={mode} && omit_live({mode})){{ FUNC_EPILOGUE; return; }}'
    result=result[:a]+body.replace('FUNC_PROLOGUE;','FUNC_PROLOGUE;'+gate)+result[b:]
# The OT payload has one checked bulk-copy candidate. Keep the translated
# scalar tail and unrolled copy intact for all noneligible spans.
a=result.index('\nvoid w2c_spyro_Shim_DrawOTag(')
b=result.index('\n}',a)
body=result[a:b]
mark='    if(dbg_layers_live)dbg_copy_live(var_l2,var_l12,var_l5,var_l7);'
assert body.count(mark)==1
assert body.count('var_B3:;\n    var_i0 = var_l12;')==1
assert body.count('w2c_spyro_shim_mask_poly_tpages(')==1
body=body.replace('FUNC_PROLOGUE;', 'FUNC_PROLOGUE; extern unsigned trial_live; extern int bulk_live(u32,u32,u32,u32);')
body=body.replace(mark,mark+'\n    if(trial_live==6 && bulk_live(var_l2,var_l12,var_l5,var_l7))goto var_B3;')
# The checked native path copies consecutive validated tags.
# The generated walker retains flushes, fallback and the traversal cap diagnostic.
start=body.index('    var_i0 = var_l2;',body.index('  var_L0:'))
assert body[start:].startswith('    var_i0 = var_l2;\n    var_i0 = i32_load_default32(')
finish=body.index('    var_i0 = var_l10;',body.index('    w2c_spyro_shim_mask_poly_tpages('))
body=body[:finish]+'    packet_done216:;\n'+body[finish:]
body=body[:start]+"""
    if(trial_live==6 && !dbg_layers_live &&
       chain_live(*instance->w2c_env_0x5F_memory_base,&var_l2,&var_l4,&var_l5,&var_l3,&var_l6)){
        var_l8=2u+(var_l6>>24);
        var_l12=SPYRO_MODULE_BASE+720064u+4*var_l5;
        var_l10=var_l6&0xffffffu;
        goto packet_done216;
    }\n"""+body[start:]
body=body.replace('extern int bulk_live(', 'extern int chain_live(u32,u32*,u32*,u32*,u32*,u32*); extern int bulk_live(')
result=result[:a]+body+result[b:]
print('PASS Xbox optional emitter gates and guarded OT payload copy')
from native_spans import optimize
result=optimize(result)
from native_loops import loops
result=loops(result)
references=[]
for kind,name in enumerate(('DPCS','INTPL','AVSZ3_cmd')):
    pos=result.index('\nvoid w2c_spyro_'+name+'(')
    end=result.index('\n}',pos)+2
    original=result[pos:end]
    assert original.count('FUNC_PROLOGUE;')==1
    references.append(original.replace('w2c_spyro_', 'ref216_'))
    code=f"""
  extern unsigned native_live,shade_calls_live[3];
  if((native_live&4) && shade216(*instance->w2c_env_0x5F_memory_base,var_p0,{kind})){{
    ++shade_calls_live[{kind}];
    FUNC_EPILOGUE;
    return;
  }}"""
    result=result[:pos]+original.replace('FUNC_PROLOGUE;', 'FUNC_PROLOGUE;'+code)+result[end:]
Path('host-build/native_shade.inc').write_text(''.join(references))
result=result.replace('#include "native_spans.h"', '#include "native_spans.h"\n#include "native_geometry.h"')
for name,kind in [('Psyz_GteRtps',0),('RTPS',0),('Psyz_GteRtpt',1),('RTPT',1),('NCLIP_cmd',2)]:
    pos=result.index('\nvoid w2c_spyro_'+name+'(')
    pos=result.index('{',pos)+1
    group=[0,1,3][kind]
    cmd='524288u' if name.startswith('Psyz') else 'var_p0'
    result=result[:pos]+f"""
  extern unsigned native_live,geo_calls_live[3];
  if(native_live & {2 if kind==2 else 1}u){{
    FUNC_PROLOGUE;
    uint64_t clock_live=x_gte_enter({group});
    int success216=geometry216(*instance->w2c_env_0x5F_memory_base,{cmd},{kind});
    x_gte_leave({group},clock_live);
    FUNC_EPILOGUE;
    if(success216){{++geo_calls_live[{kind}];return;}}
  }}
"""+result[pos:]
from native_dispatch import specialize216
result=specialize216(result)
from native_dispatch import worker216
result=worker216(result)
# Common rotation, light and colour commands read the module's pointer
# tables, GTE state and constants. Keep the translated exceptional and
# stack cases intact. Prove each full-width effective address separately.
a=result.index('\nvoid w2c_spyro_MVMVA(')
b=result.index('\n}',a)+2
orig=result[a:b]
types216={'i32_load':'u32','i32_load16_s':'s16','i32_load16_u':'u16',
          'i32_store':'u32','i32_store16':'u16','i32_load8_u':'u8'}
def mv216(m):
    dst,op,reg,disp,val=m.groups()
    ty=types216[op]
    addr=f'(u64){reg}+{disp or 0}u'
    action=(f'{ty} v;__builtin_memcpy(&v,bank_live+off,sizeof v);{dst}=(u32)v;' if dst else
            f'{ty} v=({ty}){val};__builtin_memcpy(bank_live+off,&v,sizeof v);')
    return ('  {u64 off='+addr+'-SPYRO_MODULE_BASE;'
            'if(bank_live && off<=78712-sizeof('+ty+')){'+action+'++mv_hits216;}else{'+m[0].strip()+'}}')
pat=re.compile(r'^  (?:(var_i\d+) = )?(i32_\w+)_default32\(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, \(u64\)\((var_i\d+)\)(?: \+ (\d+)u)?(?:, (var_i\d+))?\);$',re.M)
fast,n=pat.subn(mv216,orig)
assert n==orig.count('_default32(')==34 and fast.count('FUNC_EPILOGUE;')==1
fast=fast.replace('FUNC_PROLOGUE;', '''FUNC_PROLOGUE;
  extern unsigned native_live;
  uint8_t *bank_live=native_live==7?span_live(*instance->w2c_env_0x5F_memory_base,0,78712):NULL;
  unsigned mv_hits216=0;''').replace('FUNC_EPILOGUE;', 'x_direct_module_hits+=mv_hits216; FUNC_EPILOGUE;')
# The two frequent rotation commands use register inputs and CV=3.
# Neither command touches stack bytes. Keep the full path for all other
# modes and for vectors outside the checked register input region.
fast=fast.replace('unsigned mv_hits216=0;', '''unsigned mv_hits216=0;
#if defined(X_live_LEAN) || defined(X216_MEASURE_ROTATION)
  if(bank_live && (var_p0==4743186u || var_p0==4841490u)){
    const uint8_t *slot=bank_live+8528+(var_p0==4841490u?12:0);
    u32 x=(u32)s32g_live(slot+32)-(SPYRO_MODULE_BASE+78496u);
    u32 y=(u32)s32g_live(slot+16)-(SPYRO_MODULE_BASE+78496u);
    u32 z=(u32)s32g_live(slot)-(SPYRO_MODULE_BASE+78496u);
    if(x<=36 && y<=36 && z<=36){
      uint8_t *p=bank_live+78496;
      FUNC_PROLOGUE;
      rotate216(p,bank_live+5236,s16g_live(p+x),s16g_live(p+y),s16g_live(p+z));
      FUNC_EPILOGUE;
      FUNC_EPILOGUE;
      return;
    }
  }
#endif''')
result=result[:a]+fast+result[b:]
Path('host-build/native_mv.inc').write_text((orig.replace('w2c_spyro_MVMVA','ref216_mv')+fast).replace('w2c_spyro_mat_vec','ref216_matrix'))
# PauseMenu_Draw builds the grayscale snapshot from the first OT only.
a=result.index('\nvoid w2c_spyro_PauseMenu_Draw(')
b=result.index('\n}',a)
draw=result[a:b]
call='  w2c_spyro_Shim_DrawOTag(instance, var_i0);'
assert draw.count(call)>=2 and draw.index(call)<draw.index('w2c_spyro_StoreImage(')<draw.rindex(call)
draw=draw.replace(call,"""  extern u32 pause_begin_live(void);
  extern void pause_end_live(u32);
  u32 saved216=pause_begin_live();
"""+call+"""
  pause_end_live(saved216);""",1)
result=result[:a]+draw+result[b:]
resume='  w2c_spyro_ExitPauseMenuToGame(instance, var_i0);'
assert result.count(resume)==1
result=result.replace(resume,resume+'\n  extern void resume_pad_live(void); resume_pad_live();')
print('PASS snapshot-only OT and resume hook locations')
# Use one register-sized address only at sites with NO wasm displacement.
# The existing wrapped effective-address path stays wide everywhere else.
def compact216(result):
    functions=['x_wait_world','x216_ha_RasterizeSpritePrimQueue','x216_actors','x216_ha_EmitSkyMesh','x216_ha_EmitSkyMeshFogged',
        'x216_ha_BuildActorDrawList','x216_ha_BuildSecondaryActorDrawList',
        'x216_RasterizeSpyroModel','x216_EmitSecondaryActorPrimitives']
    pattern=re.compile(r'(?:xhot216|x107)_i32_(\w+)_default32\(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, \(u64\)\((var_i\d+)\)(?:, (var_i\d+))?\)')
    defs={}
    def sub(m):
        op,addr,value=m.groups()
        ty={'store16':'u16','store8':'u8','store':'u32','load':'u32','load16_s':'s16',
            'load16_u':'u16','load8_s':'s8','load8_u':'u8'}[op]
        name='compact216_'+op
        if value:
            defs[op]=f'static __attribute__((noinline)) void {name}(u32 a,u32 v){{ {ty} t=({ty})v; __builtin_memcpy(compact_ptr_live(a,sizeof t),&t,sizeof t); }}'
        else:
            defs[op]=f'static __attribute__((noinline)) u32 {name}(u32 a){{ {ty} t; __builtin_memcpy(&t,compact_ptr_live(a,sizeof t),sizeof t); u32 v=(u32)t; FORCE_READ_INT(v); return v; }}'
        return name+'('+addr+(','+value if value else '')+')'
    total=0
    for name in functions:
        a=result.index('static void '+name+'(')
        b=result.index('\n}',a)
        body,n=pattern.subn(sub,result[a:b])
        if name=='x_wait_world':assert n==820
        total+=n
        result=result[:a]+body+result[b:]
    print('PASS compact checked zero-displacement sites',total)
    marker='#define X107_DEFINE_LOAD('
    assert result.count(marker)==1
    return result.replace(marker,'\n'.join(defs.values())+'\n'+marker)
result=compact216(result)
# Dispatch only after checking the actual table signature and target.
first=len(result)
# Actor, secondary and player commands have constant opcodes too. Reuse the
# checked table dispatch for the six supported targets and the original
# indirect call for other commands. The matrix and register data stay live.
for name,count in [('x_wait_world',38),('x216_ha_RasterizeSpritePrimQueue',22),
                   ('x216_actors',14),('x216_ha_BuildActorDrawList',7),
                   ('x216_ha_BuildSecondaryActorDrawList',7),
                   ('x216_EmitSecondaryActorPrimitives',21),('x216_RasterizeSpyroModel',35)]:
    pos=result.index('static void '+name+'(w2c_spyro* instance')
    first=min(first,pos)
    end=result.index('\n}',pos)
    old=result[pos:end]
    assert old.count('w2c_spyro_ha_gte_command(instance,')==count
    result=result[:pos]+old.replace('w2c_spyro_ha_gte_command(instance,','command_live(instance,')+result[end:]
result=result[:first]+'#include "native_command.h"\n'+result[first:]
print('PASS 60 world and sprite plus 84 actor and player geometry command sites')
from native_project import project216
result=project216(result)
from native_options import options216, pause_luma216
from native_rumble import enable225
result=enable225(pause_luma216(options216(result)))

from native_credits_clock import credits_clock216
result=credits_clock216(result)
# Set the one-shot target only on the guest worker, inside the existing
# wasm trap boundary. Do not change the original title path or any loader.
boot='  var_i0 = w2c_spyro_NativeBootToLevel(instance);'
tick='    w2c_spyro_GamestateUpdate(instance);'
assert result.count(boot)==result.count(tick)==1
result=result.replace(boot, """  extern unsigned boot_level_live;
  if(boot_level_live)w2c_spyro_native_set_boot_level_0(instance,boot_level_live);
"""+boot)
result=result.replace(tick,tick+"""
    extern unsigned boot_fly_live;
    if(boot_fly_live){
      w2c_spyro_native_skip_intro_fly_0(instance);
      if(w2c_spyro_native_in_gameplay_0(instance))boot_fly_live=0;
      else --boot_fly_live;
    }""")
from native_spectator import instrument
result=instrument(result)
out=Path('host-build/guest_native.c')
if not out.exists() or out.read_text()!=result:out.write_text(result)
print('PASS 321 actor memory sites specialized, original arithmetic and control flow verified')

# Preserve a hook-free source for fixtures which extract wasm2c fragments.
# Only the timed unit goes to the NXDK compiler.
labels=re.findall(r'^HOT_live\((\w+)\)$',Path('native_ids.inc').read_text(),re.M)
seen=[]
def attach_live(m):
    seen.append(m[1])
    return m[0]+'\n  TIME_live('+m[1]+');'
hot=re.sub(r'^(?:static )?\w+ w2c_spyro_('+'|'.join(labels)+r')\(w2c_spyro\* instance[^;\n]*\) \{$',attach_live,result,flags=re.M)
assert sorted(seen)==sorted(labels) and len(labels)==len(set(labels)),set(labels)-set(seen)
hot='#include "native_hot.h"\n'+hot
# Only the NXDK guest drops diagnostic writes. Host reference fixtures
# still exercise the counted variants and the same checked mapping guards.
hot=hot.replace('#include "direct_direct.h"', '#include "native_scalar.h"')
hot=hot.replace('xbox_direct_scalar_checked(addr, sizeof(t1))','SCALAR_live(addr, sizeof(t1))')
hot,n=re.subn(r'\+\+x_direct_module_hits;|x_direct_module_hits\+=(?:hits105|hits_live|mv_hits216);|\+\+transfers_live\[path-1\];','',hot)
assert n==38,n
assert hot.count('dispatch_calls_live+=advanced216;')==1
hot=hot.replace('dispatch_calls_live+=advanced216;','')
hot,count=re.subn(r'\+\+(?:(?:geo_calls_live|shade_calls_live)\[[012]\]|dispatch_calls_live|matrix_calls_live);','(void)0;',hot)
assert count==10,count
hot=hot.replace('#include "gte_gte.h"', '#include "gte_gte.h"\n#define x_gte_enter(group) 0u\n#define x_gte_leave(group,start) ((void)(start))')
# Keep the translated fallback and the bulk chain on the same ownership map.
mark='    if(dbg_layers_live)dbg_copy_live(var_l2,var_l12,var_l5,var_l7);'
assert hot.count(mark)==1
hot=hot.replace(mark,mark+'\n    precision_tag_live(var_l2,var_l12,var_l5,var_l7);')
mark='if(dbg_layers_live)dbg_end_live();'
assert hot.count(mark)==1
hot=hot.replace(mark,mark+' precision_reset_live();')
# Limit ownership to the exact checked draw-list producers. Never include
# intervening sprites, HUD, shadows, particles or flame ribbons.
for name,layer in [('EmitActorDrawList',2),('EmitSecondaryActorPrimitives',3),('RasterizeSpyroModel',4)]:
    a=hot.index('void w2c_spyro_'+name+'(w2c_spyro* instance')
    b=hot.index('\n}',a)
    body=hot[a:b]
    marker='w2c_spyro_ha_'+name+'(instance, var_i0, var_i1);'
    assert body.count(marker)==1
    body=body.replace(marker, f'model_begin_live({layer},dbg_cursor_live()); '+marker+' model_finish_live(dbg_cursor_live());')
    hot=hot[:a]+body+hot[b:]
# Begin a fresh motion history before model projection. Latch the camera
# when the same frame's ordering table is handed off, before the next update.
for routine,code in (
    ('GamestateDraw','begin_draw_native(&precision_live.motion);'),
    ('Shim_DrawOTag','extern void pose_motion(void); pose_motion();')):
    a=hot.index('void w2c_spyro_'+routine+'(w2c_spyro* instance')
    i=hot.index('  FUNC_PROLOGUE;',a)+len('  FUNC_PROLOGUE;')
    assert i<hot.index('\n}',a)
    hot=hot[:i]+code+hot[i:]
mark='  w2c_spyro_ha_EmitSkyMesh(instance, var_i0, var_i1);'
assert hot.count(mark)==1
hot=hot.replace(mark, """  extern u32 dbg_cursor_live(void);
  u32 sky226=dbg_cursor_live();
"""+mark+"""
  u32 end226=dbg_cursor_live();
  if(sky226-0x80200000u<0x100000u && end226>sky226 &&
     ((end226-1)^sky226)<0x80000u && !((sky226|end226)&3)){
    precision_live.motion.sky_lo=sky226; precision_live.motion.sky_hi=end226; precision_live.ready=1;
  }""")
# Fixed, non-yielding render loops only. Reject generator drift rather
# than binding a register pointer across an unknown function boundary.
commands={1572865:'RTPS',20971526:'NCLIP_cmd',7864336:'DPCS',9961489:'INTPL',26214461:'AVSZ3_cmd'}
sites=0
for name in ('x_wait_world','x216_ha_RasterizeSpritePrimQueue','x216_actors',
             'x216_EmitSecondaryActorPrimitives','x216_RasterizeSpyroModel'):
    a=hot.index('static void '+name+'(w2c_spyro* instance')
    b=hot.index('\n}',a)
    body=hot[a:b]
    assert body.count('uint8_t *bound216=bind_live(instance,')==1
    if name=='x_wait_world':
        # This fixed function cannot yield, rebind guest RAM or replace the
        # primitive arena. Cache the owner pair beside the existing scratch
        # binding. Keep uncommon regions and straddles on the checked mapper.
        mark='uint8_t *scratch216=owner216?owner216->scratch:NULL;'
        assert body.count(mark)==1
        body=body.replace(mark,mark+"""
  uint8_t *ram216=owner216?owner216->ram:NULL;
  uint8_t *arena216=owner216 && owner216==x_live_prim_owner?x_live_prim_buffer:NULL;""")
        from native_emit import emit216
        body=emit216(body)
        def direct(m):
            op,addr,val=m.groups()
            size='1' if '8' in op else '2' if '16' in op else '4'
            original=m[0]
            if val:
                ty='u'+str(8*int(size))
                return (f'do {{ u32 off={addr}-XBOX_primitive_PRIM_BASE; '
                        f'if(arena216 && off<=XBOX_primitive_PRIM_BYTES-{size}u){{ '
                        f'{ty} t=({ty}){val}; __builtin_memcpy(arena216+off,&t,{size}); '
                        f'}}else {original}; }}while(0)')
            return f'world216_{op}(ram216,{addr})'
        body,count=re.subn(r'compact216_(\w+)\((var_i\d+)(?:,(var_i\d+))?\)',direct,body)
        assert count>600,count
        print('PASS scoped world memory sites',count)
        helpers=[]
        for op,ty in [('load','u32'),('load8_u','u8'),('load8_s','s8'),('load16_u','u16'),('load16_s','s16')]:
            if 'world216_'+op+'(' in body:
                helpers.append(f"""static inline __attribute__((always_inline)) u32 world216_{op}(uint8_t *ram,u32 a){{
    u32 off=a-0x80000000u;
    if(!ram || off>SPYRO_RAM_SIZE-sizeof({ty}))return compact216_{op}(a);
    {ty} t; __builtin_memcpy(&t,ram+off,sizeof t);
    u32 v=(u32)t; FORCE_READ_INT(v); return v;
}}""")
                if op in ('load','load16_s','load16_u'):
                    helpers.append(f"""static inline __attribute__((always_inline)) u32 scratch223_{op}(uint8_t *scratch,u32 a){{
    u32 off=a-0x1f800000u;
    if(__builtin_expect(!scratch || off>SPYRO_SCRATCH_SIZE-sizeof({ty}),0))
        return compact216_{op}(a);
    {ty} t; __builtin_memcpy(&t,scratch+off,sizeof t);
    u32 v=(u32)t; FORCE_READ_INT(v); return v;
}}""")
        # Share these exact checked expansions with the other fixed producers.
        scoped_helpers='\n'.join(helpers)+'\n'
    for cmd,target in commands.items():
        pattern=r'(var_i0 = '+str(cmd)+r'u;\s+)command_live\(instance, var_i0\);'
        body,k=re.subn(pattern,r'\1run216_'+target+'(instance, bound216);',body)
        sites+=k
    hot=hot[:a]+body+hot[b:]
assert sites==102,sites
print('PASS checked register reuse at',sites,'fixed commands')
# The actor, sprite and sky passes are non-yielding. Reuse precisely the
# same owner-checked, zero-displacement RAM reads and arena writes as terrain.
# Stack, scratch, alias, straddling and all displaced accesses retain their
# original mapping. Reject changes to the translated call graph at build time.
counts={'actors':218,'EmitSecondaryActorPrimitives':282,'RasterizeSpyroModel':300,
        'ha_RasterizeSpritePrimQueue':121,'ha_BuildActorDrawList':43,
        'ha_BuildSecondaryActorDrawList':45,'ha_EmitSkyMesh':56,'ha_EmitSkyMeshFogged':44}
for name,expected in counts.items():
    a=hot.index('static void x216_'+name+'(w2c_spyro* instance')
    b=hot.index('\n}',a)
    body=hot[a:b]
    assert body.count('FUNC_PROLOGUE;')==1 and 'CALL_INDIRECT' not in body
    assert set(re.findall(r'w2c_spyro_(\w+)\(',body)) <= {'ha_gte_command','ha_bad_jump','ha_lwl','ha_lwr'}
    body=body.replace('FUNC_PROLOGUE;',"""FUNC_PROLOGUE;
  SpyroMemory *owner216=x_direct_memory;
  uint8_t *ram216=owner216?owner216->ram:NULL;
  uint8_t *arena216=owner216 && owner216==x_live_prim_owner?x_live_prim_buffer:NULL;""")
    body,count=re.subn(r'compact216_(\w+)\((var_i\d+)(?:,(var_i\d+))?\)',direct,body)
    assert count==expected,(name,count)
    hot=hot[:a]+body+hot[b:]
marker='#define X107_DEFINE_LOAD('
assert hot.count(marker)==1
hot=hot.replace(marker,scoped_helpers+marker)
print('PASS scoped model, sprite and sky accesses',sum(counts.values()))
# NXDK's malloc.h already defines the function-like alloca macro.
hot=hot.replace('#define alloca _alloca\n','#ifndef alloca\n#define alloca _alloca\n#endif\n')
hot='#define X_live_LEAN 1\n#include "native_precision.h"\n'+hot
print('PASS omitted legacy actor surveys, nested GTE timing and',n,'guest counter updates')
from native_midpoint import insert217
hot=insert217(hot)
from native_bind import specialize221
hot=specialize221(hot,["x_wait_world"]+["x216_"+name for name in counts])
from native_lists import lists222
hot=lists222(hot)
from native_objects import objects227
hot=objects227(hot)
hot=hot.replace('if(!ram || off>SPYRO_RAM_SIZE-sizeof(', 'if(__builtin_expect(!ram || off>SPYRO_RAM_SIZE-sizeof(').replace('))return compact216_', '),0))return compact216_')
# The 136-byte context clear only. Retain the original checked pointer and
# the library fill for arbitrary guest requests.
ha=hot.index('void w2c_spyro_ha_enter(w2c_spyro* instance')
endha=hot.index('\n}',ha)
entry=hot[ha:endha]
fill='  memory_fill(instance->w2c_env_memory, var_i0, var_i1, var_i2);'
assert entry.count('  var_i1 = 0u;\n  var_i2 = 136u;\n'+fill)==1
hot=hot[:ha]+entry.replace(fill,'  zero_audio(xbox_memory_guest_checked((uint64_t)var_i0,136u),136u);')+hot[endha:]
print("PASS 583 checked context accesses and 136-byte context initialization")


timed=Path('host-build/guest_native_timed.c')
if not timed.exists() or timed.read_text()!=hot:timed.write_text(hot)
print('PASS Xbox unique translated profiling scopes',len(seen))
