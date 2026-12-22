"""Replace only verified, single-entry RTPS loops. Retain the original body on a miss."""
import hashlib
from pathlib import Path
import re

def project216(src):
    start=src.index('static void x_wait_world(')
    stop=src.index('\n}',start)
    body=src[start:stop]
    assert body.count('FUNC_PROLOGUE;')==body.count('FUNC_EPILOGUE;')==1
    assert 'return;' not in body
    body=body.replace('FUNC_PROLOGUE;', 'FUNC_PROLOGUE; terrain_scope_live(1);')
    body=body.replace('FUNC_EPILOGUE;', 'terrain_scope_live(0); FUNC_EPILOGUE;')
    # Match the outer culling loop before inserting its nested L34 hook.
    hashes={32:'2cc97b74dfb6a0df',34:'b7642ab94994eedd',79:'352d28490b6232c2',
            81:'625e5fdc73b7e46b',166:'3f6fa9ebca1369b9',189:'3188fb8b0ca831d6',
            212:'1d9515e55c060dc6',260:'8bca14ae19cd185d'}
    limits={166:160,189:112,212:416,260:256}
    refs=[]
    calls=[]
    # Snapshot the exact original bodies as executable test oracles.
    for n,digest,hook in (
        (14,'1a4a7d8851040cc7','terrain_copy_live(&var_l22,&var_l32,&var_l29,&var_l23)'),
        (22,'848ff574758fe057','terrain_copy_live(&var_l22,&var_l29,&var_l32,&var_l23)'),
        (295,'76357ca5db63989b','terrain_flags_live(instance,&var_l23,&var_l22,&var_l20,&var_l32,&var_l19)')):
        label=f'var_L{n}'
        tail='goto '+label+';}'
        a=body.index(label+':')
        b=body.index(tail,a)+len(tail)
        old=body[a:b]
        assert body.count('goto '+label+';')==1
        assert hashlib.sha256(old.replace('compact216','compact210').encode()).hexdigest()[:16]==digest,n
        body=body[:a]+f'if(!{hook}){{\n'+old+'\n        }'+body[b:]
        ref=re.sub(r'var_l(\d+)',r'l[\1]',old)
        refs.append(f'case {n}: {{\n'+ref+'\n return; }')
        calls.append(re.sub(r'var_l(\d+)',r'l[\1]',f'case {n}: return {hook};'))
    for n,digest in hashes.items():
        label=f'var_L{n}'
        tail='goto '+label+';}'
        assert body.count(tail)==1
        a=body.index(label+':')
        b=body.index(tail,a)+len(tail)
        old=body[a:b]
        # Keep wasm2c identifiers such as var_L189 intact when normalizing versioned helpers.
        assert hashlib.sha256(re.sub(r'(?<!var_[BLl])(?<=[a-zA-Z_])216', '181', old.replace('_live','216')).encode()).hexdigest()[:16]==digest,n
        for target in re.findall(r'var_B\d+:',old):
            assert body.count('goto '+target[:-1]+';')==old.count('goto '+target[:-1]+';')
        written=sorted(set(map(int,re.findall(r'var_l(\d+) =',old))))
        read={32:[3,5,6,8,10,24,27,30,32],34:[3,4,6,27,30,31,32,33],79:[4,5,18,19,25,27,28,29,31],
              81:[6,18,25,27,28,29,30,31]}.get(n,[23,33])
        hook='near_live' if n in limits else 'packed_live'
        call=f'{hook}(instance,bound216,regs216,{limits.get(n,n)})'
        if n not in limits:call=f'packed_live_{n}(instance,bound216,regs216)'
        if n==32:call='var_l6 && '+call
        if n==34:call='!var_l6 && '+call
        setup=' '.join(f'regs216[{i}]=var_l{i};' for i in read)
        finish=' '.join(f'var_l{i}=regs216[{i}];' for i in written)
        wrapper=f'case {n}: {{u32 regs216[34]; {setup} if(!({call}))return 0; {finish} return 1;}}'
        calls.append(re.sub(r'var_l(\d+)',r'l[\1]',wrapper))
        body=body[:a]+f'{{u32 regs216[34]; {setup} if({call}){{ {finish} goto projected216_{n}; }} }}\n'+old+f'\nprojected216_{n}:;'+body[b:]
        ref=re.sub(r'var_l(\d+)',r'l[\1]',old).replace('wasm_rt_local_memory_size = (instance->w2c_env_memory)->size;','')
        if n==32:ref=ref.replace('goto var_B31;', '__builtin_trap();').replace('var_L34','var_nested34')
        if n==34:ref=ref.replace('goto var_B33;', '__builtin_trap();')
        refs.append(f'case {n}: {{\n'+ref+'\n return; }')
    Path('host-build/native_project_call.inc').write_text('\n'.join(calls))
    Path('host-build/native_project_ref.inc').write_text('\n'.join(refs))
    print('PASS eight checked native world projection loop entries with translated fallback')
    return src[:start]+'#include "native_project.h"\n'+body+src[stop:]
