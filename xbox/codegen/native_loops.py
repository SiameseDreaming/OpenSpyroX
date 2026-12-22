"""Specialize ordinary geometry transfers in selected translated loops."""
from pathlib import Path
import re

def loops(src):
    helpers=["""
/* Worker-local span. Guest backing is fixed until the worker parks.
 * The pointer never escapes the current non-yielding render routine. */
static inline uint8_t *bind_live(w2c_spyro *vm,unsigned path){
    extern unsigned loops_live,registers_live;
    extern volatile uint32_t x105_fast;
    if(!(loops_live & path) || !registers_live || !x105_fast)return NULL;
    return span_live(*vm->w2c_env_0x5F_memory_base,78496,216);
}
"""]
    refs=[]
    for ctrl in (False,True):
        for write in (False,True):
            name=('ctrl_' if ctrl else '')+('write' if write else 'read')
            original='w2c_spyro_ha_gte_'+name
            pos=re.search(r'\n(?:void|u32) '+original+r'\(.*\) \{',src).start()
            refs.append(src[pos:src.index('\n}',pos)+2])
            # Reuse the verified PsyZ slot descriptions, including signedness.
            psyz='w2c_spyro_Psyz_Gte'+('Ctrl' if ctrl else 'Data')+('Write' if write else 'Read')
            start=re.search(r'\n(?:void|u32) '+psyz+r'\(.*\) \{',src).start()
            slots=re.search(r'static const uint8_t slots.*;',src[start:src.index('\n}',start)]).group()
            guard='r<32 && r!=24 && r!=25' if ctrl else 'r<28 && r!=15'
            typ,args,tail=('void',',u32 v',',v') if write else ('u32','','')
            action="""if(size==4)__builtin_memcpy(p,&v,4);
    else {uint16_t w=v;__builtin_memcpy(p,&w,2);}""" if write else """if(size==4){u32 v;__builtin_memcpy(&v,p,4);return v;}
    uint16_t w;__builtin_memcpy(&w,p,2);
    return size==1?(u32)(int16_t)w:w;"""
            helpers.append(f"""
static inline __attribute__((always_inline)) {typ} loop216_{name}(uint8_t *p,unsigned path,w2c_spyro *vm,u32 r{args}){{
    extern unsigned transfers_live[2];
    {slots}
    if(!p || !({guard}))return {original}(vm,r{tail});
    p+=slots[r][0];
    unsigned size=slots[r][1];
    ++transfers_live[path-1];
    ++x_direct_module_hits;
    {action}
}}
""")
    Path('host-build/native_loops.inc').write_text(''.join(refs+helpers))
    counts=[0,0]
    for routine,path in [('x216_ha_BuildActorDrawList',2),('x216_ha_BuildSecondaryActorDrawList',2),
                         ('x216_ha_RasterizeSpritePrimQueue',2),('x216_actors',2),('x_wait_world',1),
                         ('x216_RasterizeSpyroModel',2),('x216_EmitSecondaryActorPrimitives',2),
                         ('x216_ha_EmitSkyMesh',1),('x216_ha_EmitSkyMeshFogged',1)]:
        start=src.index('static void '+routine+'(w2c_spyro* instance')
        end=src.index('\n}',start)
        body,n=re.subn(r'w2c_spyro_ha_gte_((?:ctrl_)?(?:read|write))\(instance,',rf'loop216_\1(bound216,{path},instance,',src[start:end])
        assert n>0 and body.count('FUNC_PROLOGUE;')==1 and 'CALL_INDIRECT' not in body
        body=body.replace('FUNC_PROLOGUE;',f'FUNC_PROLOGUE; uint8_t *bound216=bind_live(instance,{path});')
        counts[path-1]+=n
        src=src[:start]+body+src[end:]
    pos=src.index('\nstatic void x216_ha_BuildActorDrawList(w2c_spyro* instance')
    pos=min(pos,src.index('\nstatic void x216_ha_EmitSkyMesh(w2c_spyro* instance'))
    print('Xbox world and actor register sites',counts)
    return src[:pos]+''.join(helpers)+src[pos:]
