"""Extend the checked RTPS register-block optimization to RTPT and NCLIP."""
from pathlib import Path
import re

def specialize(src):
    def get(name):
        pos=src.index('\nvoid w2c_spyro_'+name+'(')
        return src[pos:src.index('\n}',pos)+2]
    access=re.compile(r'^  (?:(var_i\d+) = )?(i32_\w+)_default32\(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, \(u64\)\((var_i\d+)\)(?: \+ (\d+)u)?(?:, (var_i\d+))?\);$',re.M)
    types={'i32_load16_s':'int16_t','i32_load16_u':'uint16_t','i32_load':'uint32_t',
           'i32_store':'uint32_t','i32_store16':'uint16_t'}
    def route(m):
        dest,op,addr,offset,value=m.groups()
        if op=='i32_load8_u':return m[0] # external UNR table
        t=types[op]
        off=int(offset or 0)
        assert off+int(re.search(r'\d+',t)[0])//8<=216
        ptr=f'block216+{off}'
        if dest: code=f'{t} v; __builtin_memcpy(&v,{ptr},sizeof v); {dest}=v;'
        else: code=f'{t} v=({t}){value}; __builtin_memcpy({ptr},&v,sizeof v);'
        return f'  if({addr}==base_live){{ {code} ++hits_live; }} else {{ {m[0].strip()} }}'
    fragments=[]
    for name,n in [('Psyz_GteRtpt',84),('RTPT',84),('NCLIP_cmd',11)]:
        body=get(name)
        assert len(access.findall(body))==body.count('_default32(')==n
        assert '78496u' in body and body.count('FUNC_EPILOGUE;')==1
        # Keep every scalar fallback and all generated arithmetic in place.
        fast=access.sub(route,body)
        prelude="""
  extern volatile uint32_t x105_fast;
  u32 base_live=*instance->w2c_env_0x5F_memory_base+78496u,hits_live=0;
  u32 offset_live=base_live-SPYRO_MODULE_BASE;
  SpyroMemory *owner216=x105_fast?x_direct_memory:NULL;
  uint8_t *block216=NULL;
  if(owner216 && owner216->module && offset_live<SPYRO_MODULE_LIMIT &&
     216u<=SPYRO_MODULE_LIMIT-offset_live && offset_live<=owner216->module_size &&
     216u<=owner216->module_size-offset_live)block216=owner216->module+offset_live;
"""
        fast=fast.replace('==base_live){','==base_live && block216){')
        fast=fast.replace('  FUNC_PROLOGUE;', '  FUNC_PROLOGUE;'+prelude).replace('  x_gte_leave(', '  x_direct_module_hits+=hits_live;\n  x_gte_leave(')
        assert fast.count('++hits_live')==n-body.count('i32_load8_u_default32(')
        assert fast.count('x_direct_module_hits+=')==1
        fragments.append(body.replace('w2c_spyro_', 'ref216_')+fast)
        src=src.replace(body,fast)
    Path('host-build/native_gte.inc').write_text('\n'.join(fragments))
    return src
