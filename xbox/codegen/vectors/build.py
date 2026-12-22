from pathlib import Path
import os
os.chdir(Path(__file__).resolve().parents[1])
def write(p,s):
    if not p.exists() or p.read_text()!=s:p.write_text(s)
out=Path('host-build')
s=(out/'guest_precision_timed.c').read_text()
from kernel import generated
write(out/'vectors.inc',generated())
marker='#include "precision_project.h"'
assert s.count(marker)==1
s=s.replace(marker,marker+'\n#include "vectors/world.h"')
for n in (0,1):
    call=f'run216_RTPS(instance, bound216); if(precision_live.collect)sample_sync(instance,{n},~0u,0);'
    assert s.count(call)==2
    s=s.replace(call,f'world_sample(instance,bound216,{n});')
write(out/'guest_vectors_timed.c',s)
