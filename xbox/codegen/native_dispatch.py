"""Bind bounded primitive runs to the normal validated draw import."""
from pathlib import Path

def specialize216(src):
    start=src.index('\nvoid w2c_spyro_mat_vec(')
    end=src.index('\n}',start)+2
    orig=src[start:end]
    Path('host-build/native_matrix.inc').write_text(orig.replace('w2c_spyro_mat_vec','ref216_matrix'))
    assert orig.count('FUNC_PROLOGUE;')==1 and orig.count('i32_load16_s_default32')==9
    code="""
  extern unsigned native_live,matrix_calls_live;
  if(native_live==7 && matrix216(*instance->w2c_env_0x5F_memory_base,var_p0,var_p1,var_p2,
                               var_p3,var_p4,var_p5,var_p6,var_p7,var_p8)){
    ++matrix_calls_live;
    FUNC_EPILOGUE;
    return;
  }"""
    src=src[:start]+orig.replace('FUNC_PROLOGUE;','FUNC_PROLOGUE;'+code)+src[end:]
    start=src.index('static u32 x216_GPU_EnqueueTrampoline(')
    end=src.index('\n}',start)+2
    old=src[start:end]
    assert old.count('var_L0:')==1 and old.count('w2c_spyro_DispatchPackets(')==1
    # The guest owns backing until it parks. Validate the entire OT and
    # dispatch stack separately, and never bypass draw-state validation.
    init="""
  extern unsigned trial_live,dispatch_calls_live;
  u32 base_live=*instance->w2c_env_0x5F_memory_base;
  u32 top216=*instance->w2c_env_0x5F_stack_pointer;
  uint8_t *ot216=trial_live==6?span_live(base_live,720064,262144):NULL;
  uint8_t *frame216=ot216?span_live(base_live,top216-48u-base_live,48):NULL;
  if(ot216 && top216>=SPYRO_STACK_BASE+48u && top216<=SPYRO_STACK_BASE+SPYRO_STACK_LIMIT){
    SpyroMemory *owner216=x_direct_memory;
    u32 end_live=top216-SPYRO_STACK_BASE;
    if(owner216 && owner216->stack && end_live<=owner216->stack_size)
        frame216=owner216->stack+(end_live-48u);
  }
  if(top216>base_live+720064u && top216-48u<base_live+982208u)frame216=NULL;"""
    route="""
    if(frame216){
      u32 offset_live=var_p0-(base_live+720064u);
      if(!(offset_live&3) && offset_live<=262144-12){
        uint8_t *rec216=ot216+offset_live;
        u32 len216=(u32)s32g_live(rec216+4);
        /* An empty OT entry only follows its link in the original loop.
         * Recheck the new offset before inspecting the next header. */
        if(!len216){
          var_p0=(u32)s32g_live(rec216);
          if(var_p0!=16777215u)goto var_L0;
          FUNC_EPILOGUE;
          return 0;
        }
        u32 first_live=wire_words_live[rec216[11]];
        if(len216<=(262144-offset_live-8)/4 && first_live && first_live<=len216){
          FUNC_PROLOGUE;
          *instance->w2c_env_0x5F_stack_pointer=top216-48;
          /* One guest stack frame can serve consecutive non-yielding
           * draws. The first uncommitted record remains at var_p0. */
          if(len216==first_live && (rec216[11]&0xf0u)==0x30u){
            u32 advanced216=direct_run_live(instance->w2c_env_instance,ot216,frame216,&var_p0);
            if(advanced216){
              dispatch_calls_live+=advanced216;
              *instance->w2c_env_0x5F_stack_pointer=top216;
              FUNC_EPILOGUE;
              if(var_p0!=16777215u)goto var_L0;
              FUNC_EPILOGUE;
              return 0;
            }
          }
          /* The first packet is already validated. Most tags end here.
           * Inspect the next header only after a draw has committed. */
          const uint8_t *wire216=rec216+8;
          u32 used216=0;
          for(;;){
            put32g_live(frame216+36,s32g_live(wire216));
            u32 got216=draw_bound_live(instance->w2c_env_instance,var_p0+8+4*used216,
                                     len216-used216,wire216);
            ++dispatch_calls_live;
            if(!got216 || got216>len216-used216)__builtin_trap();
            used216+=got216;
            if(used216==len216)break;
            wire216=rec216+8+4*used216;
            u32 need216=wire_words_live[wire216[3]];
            if(!need216 || need216>len216-used216)break;
          }
          *instance->w2c_env_0x5F_stack_pointer=top216;
          FUNC_EPILOGUE;
          if(used216<len216)
            w2c_spyro_DispatchPackets(instance,var_p0+8+4*used216,len216-used216);
          var_p0=(u32)s32g_live(rec216);
          if(var_p0!=16777215u)goto var_L0;
          FUNC_EPILOGUE;
          return 0;
        }
      }
    }"""
    new=old.replace('  FUNC_PROLOGUE;', '  FUNC_PROLOGUE;'+init).replace('  var_L0:', '  var_L0:'+route)
    # Also exercise the real translated dispatcher in the host fixture.
    a=src.index('static void x216_DispatchPackets(')
    dispatch=src[a:src.index('\n}',a)+2]
    assert ' + 36u, var_i1);' in dispatch and 'var_i1 = 48u;' in dispatch
    header='#include "native_packet_size.h"\n'
    Path('host-build/native_dispatch.inc').write_text(header+dispatch+'\n'+old.replace('x216_GPU_','ref216_GPU_')+'\n'+new)
    decl='extern u32 direct_run_live(struct w2c_env*,const uint8_t*,uint8_t*,u32*);\nextern u32 draw_bound_live(struct w2c_env*,u32,u32,const uint8_t*);\n'
    return src[:start]+header+decl+new+src[end:]

def worker216(src):
    import re
    # The matched scratch accesses have fixed wasm displacements. Dynamic
    # indices can exceed the scratch window and must retain the full fallback.
    start=src.index('static void x_wait_world(')
    end=src.index('\n}',start)
    body=src[start:end]
    assert body.count('FUNC_EPILOGUE;')==1 and 'return' not in body and 'VSync' not in body
    pattern=re.compile(r'(?:(var_i\d+) = )?xhot216_i32_(\w+)_default32\(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, (\(u64\)\(var_i\d+\) \+ 52848\d+u)(?:, (var_i\d+))?\);')
    def typed(m):
        dest,op,addr,value=m.groups()
        ty={'store16':'u16','store8':'u8','store':'u32','load':'u32','load16_s':'s16',
            'load16_u':'u16','load8_s':'s8','load8_u':'u8'}[op]
        index,base=re.fullmatch(r'\(u64\)\((var_i\d+)\) \+ (\d+)u',addr).groups()
        displacement=int(base)-0x1f800000
        assert 0<=displacement<1024
        p=f'world_index_live(scratch216,&hits_live,{index},{displacement}u,sizeof({ty}))'
        if dest:return f'{{{ty} word; __builtin_memcpy(&word,{p},sizeof word); {dest}=(u32)word;}}'
        return f'{{{ty} word=({ty}){value}; __builtin_memcpy({p},&word,sizeof word);}}'
    body,count=pattern.subn(typed,body)
    assert count==421,count
    body=body.replace('FUNC_PROLOGUE;','''FUNC_PROLOGUE;
  SpyroMemory *owner216=x_direct_memory;
  uint8_t *scratch216=owner216?owner216->scratch:NULL;
  unsigned hits_live=0;''').replace('FUNC_EPILOGUE;', '''x_wait_scratch+=hits_live; x_gte_scratch+=hits_live; x_worker_live.scratch+=hits_live;
  extern unsigned world_hits_live;
  world_hits_live+=hits_live;
  FUNC_EPILOGUE;''')
    src=src[:start]+body+src[end:]
    # Sample sibling stages, excluding any call that crosses a worker park.
    names=['GamestateUpdate','BuildRenderEntityLists','ComposeFrameScene','SetupFrameOT',
           'DrawPortalsAndSky','RasterizeEmitList','LinkOTPrimitives','Shim_DrawOTag']
    for i,name in enumerate(names):
        start=src.index('\nvoid w2c_spyro_GamestateDraw(') if i else 0
        end=src.index('\n}',start) if i else len(src)
        region=src[start:end]
        match=re.findall(r'^ +(?:var_i0 = )?w2c_spyro_'+name+r'\(instance[^;]*;',region,re.M)
        assert len(match)==1,(name,len(match))
        timed="""  {
    extern volatile unsigned epoch_live;
    extern unsigned stage_cycles_live[8];
    unsigned before216=epoch_live;
    uint64_t tick_live=x_gte_profile?xbox_timing_read_tsc():0;
"""+match[0]+f"""
    if(tick_live && epoch_live==before216)stage_cycles_live[{i}]+=(unsigned)(xbox_timing_read_tsc()-tick_live);
  }}"""
        src=src[:start]+region.replace(match[0],timed)+src[end:]
    return src
