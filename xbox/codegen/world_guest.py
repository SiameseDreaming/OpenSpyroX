from pathlib import Path
import re
s=Path('host-build/guest_timing.c').read_text()
name='w2c_spyro_ha_RenderWorldChunks'
a=s.index('\nvoid '+name+'(')
b=s.index('\n}',a)+2
body=s[a:b]
ops=re.findall(r'\b(i\d+_\w+)_default32\(',body)
assert len(ops)==1452 and body.count('FUNC_PROLOGUE;')==1
defs=s[s.index('#define DEFINE_LOAD(name,'):s.index('DEFINE_LOAD(i32_load,')]
assert defs.count('xbox_direct_scalar_checked')==2
defs=defs.replace('xbox_direct_scalar_checked','x_wait_checked').replace('DEFINE_', 'X107_DEFINE_')
for op in sorted(set(ops)):
    line=re.search(r'^DEFINE_(?:LOAD|STORE)\('+op+r',.*$',s,re.M)[0]
    defs+='X107_'+line.replace('('+op+',','(x107_'+op+',')+'\n'
clone=re.sub(r'\b(i\d+_\w+)_default32\(',r'x107_\1_default32(',body).replace('void '+name,'static void x_wait_world')
original=body.replace('  FUNC_PROLOGUE;', '''  if(x_wait_fast){x_wait_world(instance,var_p0,var_p1); return;}
  FUNC_PROLOGUE;''')
s=s[:a]+clone+original+s[b:]
pos=s.index('DEFINE_LOAD(i32_load,')
s=s[:pos]+'#include "world_world.h"\n'+defs+s[pos:]
out=Path('host-build/guest_world.c')
if not out.exists():out.write_text(s)
elif s!=out.read_text():raise SystemExit('Unexpected private guest')
