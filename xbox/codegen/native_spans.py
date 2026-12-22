"""Generate register tables from the translated cases, retaining their fallbacks."""
import re
from pathlib import Path

def optimize(src):
    src=src.replace('#include "native_world.h"', '#include "native_world.h"\n#include "native_spans.h"')
    def body(name):
        start=re.search(r'\n(?:void|u32) w2c_spyro_'+name+r'\(.*\) \{',src).start()
        return src[start:src.index('\n}',start)+2]
    extracts=[]
    for group,n in [('Data',28),('Ctrl',32)]:
        for op in ['Read','Write']:
            name='Psyz_Gte'+group+op
            old=body(name)
            assert old.count('_default32(')==old.count('78496u;')==n
            assert all(f'case {i}: goto var_B{n-i};' in old for i in range(n))
            simple=old
            guard=''
            if group=='Ctrl':
                # OFX and OFY have special shifts. Always keep their generated branches.
                guard=' && var_p0!=24 && var_p0!=25'
                assert old.count('var_i2 = 16u;' if op=='Write' else 'var_i1 = 16u;')==2
                simple=old.replace('  var_i2 = 16u;\n  var_i1 = (u32)((s32)var_i1 >> (var_i2 & 31));\n','')
            cases=re.findall(r'var_B(\d+):;\n  var_i0 = \(\*instance->w2c_env_0x5F_memory_base\);\n  var_i1 = 78496u;\n  var_i0 \+= var_i1;\n(?:  var_i1 = var_p1;\n)?  (?:var_i0 = )?i32_(\w+)_default32\(.*?\(u64\)\(var_i0\)(?: \+ (\d+)u)?(?:, var_i1)?\);',simple)
            assert len(cases)==n
            table=[]
            for i,(label,kind,off) in enumerate(cases):
                assert int(label)==n-i
                width={'load':4,'store':4,'store16':2,'load16_u':2,'load16_s':1}[kind]
                assert int(off or 0)+(4 if width==4 else 2)<=216
                table.append('{%d,%d}'%(int(off or 0),width))
            cmd="""u32 v;
      if(k==4){__builtin_memcpy(&v,p,4);}
      else {uint16_t w;__builtin_memcpy(&w,p,2);v=k==1?(u32)(int16_t)w:w;}
      FUNC_EPILOGUE;return v;""" if op=='Read' else """if(k==4){__builtin_memcpy(p,&var_p1,4);}
      else {uint16_t w=(uint16_t)var_p1;__builtin_memcpy(p,&w,2);}
      FUNC_EPILOGUE;return;"""
            fast="""
  extern volatile uint32_t x105_fast;
  extern unsigned registers_live;
  if(x105_fast && registers_live && var_p0<%du%s){
    static const uint8_t slots[%d][2]={%s};
    uint8_t *p=span_live(*instance->w2c_env_0x5F_memory_base,78496,216);
    if(p){
      p+=slots[var_p0][0];unsigned k=slots[var_p0][1];
      ++x_direct_module_hits;
      %s
    }
  }"""%(n,guard,n,','.join(table),cmd)
            new=old.replace('  FUNC_PROLOGUE;', '  FUNC_PROLOGUE;'+fast)
            extracts.append(old.replace('w2c_spyro_', 'ref216_')+new)
            src=src.replace(old,new)
    Path('host-build/native_regs.inc').write_text('\n'.join(extracts))
    advance=body('xa_advance_input')
    old=body('Psyz_CdPullSamples')
    assert advance.count('131464u;')==14 and advance.count('16140u')==2
    assert advance.split('  var_B1:;')[-1].count('_default32(')==17
    assert old.count('w2c_spyro_xa_advance_input(instance)')==2
    pattern=re.compile(r'^( +)(?:(var_i\d+) = )?xcd216_i32_(\w+)_default32\(.*?\(u64\)\((var_i\d+)\) \+ (161\d\d)u(?:, (var_i\d+))?\);$',re.M)
    def rewrite(m):
        indent,dest,kind,reg,off,value=m.groups()
        typ={'load':'u32','load16_s':'int16_t','load16_u':'uint16_t','store':'u32'}[kind]
        assert int(off)+(4 if typ=='u32' else 2)<=16184
        if dest: code=f'{typ} x;__builtin_memcpy(&x,xa216+{off},sizeof x);{dest}=(u32)x;'
        else: code=f'{typ} x={value};__builtin_memcpy(xa216+{off},&x,sizeof x);'
        return f'{indent}if(xa216 && {reg}==SPYRO_MODULE_BASE+131464u){{{code}++x_direct_module_hits;}}else{{{m[0].strip()}}}'
    new,n=pattern.subn(rewrite,old)
    assert n==20,n
    new=new.replace('  FUNC_PROLOGUE;', '''  FUNC_PROLOGUE;
  uint8_t *xa216=span_live(*instance->w2c_env_0x5F_memory_base,131464,16184);''')
    new=new.replace('w2c_spyro_xa_advance_input(instance)', '(advance_live(xa216)?1u:w2c_spyro_xa_advance_input(instance))')
    Path('host-build/native_cd.inc').write_text(advance+old.replace('w2c_spyro_Psyz_CdPullSamples','ref216_cd')+new)
    # Preserve the translated frames-per-sector value for filtered gaps.
    # Use its original silence fill and ring update; only bypass sector I/O.
    assert advance.count('  var_B6:;')==1
    assert advance.count('  var_l3 = var_i1;')==1
    assert '  var_i1 = 504u;' in advance and '  var_i2 = 252u;' in advance
    marker='  var_L4:'
    assert advance.count(marker)==1 and advance.count('goto var_L4;')==1
    assert 'var_i4 = 148176u;' in advance and 'var_i1 = 167020u;' in advance
    assert advance.count('16184u')==2 and advance.count('var_B2:;')==1
    hook="""
  {
    extern int stream_live(uint8_t *,u32,u32);
    uint8_t *m216=span_live(*instance->w2c_env_0x5F_memory_base,0,167032u);
    int hit216=m216?stream_live(m216,var_l0,var_l4):0;
    if(hit216==2){
      var_l4=1u;
      goto var_B6;
    }
    if(hit216==1){
      var_l3=2016u;
      var_l7=0u;
      goto var_B2;
    }
  }
"""
    packed=advance.replace(marker,hook+marker)
    Path('host-build/native_xa.inc').write_text(packed.replace('w2c_spyro_xa_advance_input','packed_advance216'))
    return src.replace(old,new).replace(advance,packed)
