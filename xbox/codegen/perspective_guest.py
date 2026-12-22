"""Specialize the two generated RTPS paths without rewriting GTE arithmetic."""
from pathlib import Path
import re

src=Path('host-build/guest_gte.c').read_text()
prefix='w2c_spyro_'
def get(name):
    pos=src.index('\nvoid '+prefix+name+'(')
    return src[pos:src.index('\n}',pos)+2]

helper=get('Psyz_GteRtps')
rtps=get('RTPS')
types={'i32_load16_s':'int16_t','i32_load16_u':'uint16_t','i32_load':'uint32_t',
       'i64_load':'uint64_t','i32_store':'uint32_t','i32_store16':'uint16_t','i64_store':'uint64_t'}
access=re.compile(r'^  (?:(var_i\d|var_j\d) = )?(\w+)_default32\(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, \(u64\)\((var_i\d)\)(?: \+ (\d+)u)?(?:, (var_[ij]\d))?\);$',re.M)
def replace(m):
    dest,op,addr,offset,value=m.groups()
    if op=='i32_load8_u': return m[0]  # dynamic UNR table
    t=types[op]
    off=int(offset or 0)
    assert off+int(re.search(r'\d+',t)[0])//8<=216
    ptr=f'block105+{off}'
    if dest:
        code=f'{t} v; __builtin_memcpy(&v,{ptr},sizeof v); {dest}=v;'
    else:
        code=f'{t} v=({t}){value}; __builtin_memcpy({ptr},&v,sizeof v);'
    return f'''  if ({addr}==base105) {{ {code} ++hits105; }}
  else {{ {m[0].strip()} }}'''

def clone(body):
    assert len(access.findall(body))==body.count('_default32(') and body.count('_default32(')>50
    body=access.sub(replace,body)
    body=body.replace('void w2c_spyro_', 'static void x105_').replace('w2c_spyro_Psyz_GteRtps(instance);','x105_Psyz_GteRtps(instance,base105,block105);')
    return body.replace(') {',', u32 base105, uint8_t *block105) {',1).replace('  FUNC_PROLOGUE;', '  FUNC_PROLOGUE;\n  u32 hits105=0;').replace('  x_gte_leave(','''  x_direct_module_hits+=hits105;
  x105_hits+=hits105;
  x_gte_leave(''')

prelude='''
extern volatile uint32_t x105_fast;
extern uint32_t x105_hits;
'''
dispatch='''
  if(x105_fast){
    SpyroMemory *owner105=x_direct_memory;
    u32 base105=*instance->w2c_env_0x5F_memory_base+78496u;
    u32 off105=base105-SPYRO_MODULE_BASE;
    if(owner105 && owner105->module && off105<SPYRO_MODULE_LIMIT &&
       216u<=SPYRO_MODULE_LIMIT-off105 && off105<=owner105->module_size &&
       216u<=owner105->module_size-off105){
      x105_RTPS(instance,var_p0,base105,owner105->module+off105);
      return;
    }
  }
'''
new=prelude+clone(helper)+clone(rtps)+rtps.replace(') {',') {'+dispatch,1)
for name,data in [('guest_perspective.c',src.replace(rtps,new)),
                  ('perspective_rtps.inc',helper+rtps.replace('w2c_spyro_RTPS','reference_RTPS')+new)]:
    path=Path('host-build')/name
    if not path.exists(): path.write_text(data)
    elif path.read_text()!=data: raise SystemExit(f'Unexpected private source {path}')
