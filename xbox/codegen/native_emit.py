"""Specialize verified straight-line primitive emitters in the non-yielding world pass."""
import hashlib
from pathlib import Path
import re

# Body fingerprint -> scratch indices, XY locals, texture address, CLUT,
# combined UV, first UV and Gouraud quad-to-triangle opcode correction.
GT3 = {
 'c9b99d381b34': (33,22,21,30,5,18,31,23,6,True),
 'f5d5a66ca116': (31,23,18,4,5,20,6,30,29,False),
 '3a8ee0ef3c6b': (18,31,33,5,7,32,6,30,19,True),
 '9bb760c10cdc': (18,33,21,5,7,32,31,30,20,True),
 '4514acbf1e47': (18,23,33,6,5,32,31,30,19,True),
 '7ba6e103557c': (21,31,29,8,'p1',18,5,6,20,False),
 'f997e4037310': (21,31,29,8,'p1',18,6,5,20,False),
 '1b5c6a75b3e4': (21,23,29,5,8,18,6,22,20,False),
}
PLAIN={'1bf9048c7aa2':(46,8),'c93b98f01179':(36,6),'d643820d23a0':(23,12)}

def local(n):
    return 'var_p1' if n=='p1' else f'var_l{n}'

def emit216(body):
    lines=body.splitlines()
    refs=[];native=[];setup=[]
    def fixture(text):
        text=re.sub(r'var_l(\d+)',r'l[\1]',text)
        return re.sub(r'var_i(\d+)',r'l[4\1]',text).replace('var_p1','l[49]')
    for i,line in enumerate(lines):
        if not re.fullmatch(r'\s*var_i1 = (100663296|134217728|150994944|201326592)u;',line):continue
        for length,bias in [(81,70),(79,68),(46,1),(36,1),(23,1)]:
            start=i-bias
            old='\n'.join(lines[start:start+length])
            key=hashlib.sha256(re.sub(r'(?<!var_[BLl])(?<=[a-zA-Z_])216','211',old.replace('_live','216')).encode()).hexdigest()[:12]
            if key not in GT3 and key not in PLAIN:continue
            n=len(refs)
            guard='arena216 && offset_live<=XBOX_primitive_PRIM_BYTES-'
            if key in GT3:
                a,b,c,x,y,t,cl,uv,u,adjust=GT3[key]
                setup.append(f'case {n}: l[{a}]=ia;l[{b}]=ib;l[{c}]=ic;l[{t}]=0x80000003u;break;')
                a,b,c,x,y,t,cl,uv,u=map(local,(a,b,c,x,y,t,cl,uv,u))
                # One variant reuses the first color local for the texture word.
                page=re.search(r"compact216_load\(var_i0\);\s+(var_l\d+) = var_i0;",old)[1]
                assert page in (a,b)
                guard+=f'40u && scratch216 && {a}<=SPYRO_SCRATCH_SIZE-12u && {b}<=SPYRO_SCRATCH_SIZE-12u && {c}<=SPYRO_SCRATCH_SIZE-12u'
                # Each offset can be unaligned. Keep the guest texture read
                # between the original two sets of writes even on a trap.
                code=f'''const uint8_t *a_live=scratch216+{a},*b216=scratch216+{b},*c216=scratch216+{c};
        {x}=(u32)s32g_live(a_live); {y}=(u32)s32g_live(b216);
        put32g_live(dst216+32,s32g_live(c216));
        put32g_live(dst216+20,{y}); put32g_live(dst216+8,{x});
        {a}=(u32)s32g_live(a_live+8); {b}=(u32)s32g_live(b216+8);
        put32g_live(dst216+28,s32g_live(c216+8));
        put32g_live(dst216+16,{b}); put32g_live(dst216+4,{a}{'-0x08000000u' if adjust else ''});
        {page}=world216_load(ram216,{t}+4u);
        put32g_live(dst216+36,{cl}+({uv}&65535u));
        put32g_live(dst216+12,{cl}+({u}&65535u));
        put32g_live(dst216,0x09000000u);
        var_i0=var_l2+24u;var_i3=16;var_i2=(u32)((s32){uv}>>16);
        var_i1={page}+var_i2;put32g_live(dst216+24,var_i1);'''
            else:
                assert length==PLAIN[key][0]
                words=PLAIN[key][1]
                guard+=str((1+words)*4)+'u'
                setup.append(f'case {n}: break;')
                code=f'put32g_live(dst216,{words}u<<24);\n'
                if words==12:
                    for off,reg in ((48,29),(36,30),(24,31),(12,18)):
                        code+=f'        put32g_live(dst216+{off},var_l{reg});\n'
                    code+='        var_i0=var_l2+12u;var_i1=var_l18;'
                else:
                    regs=[23,29,8,30,9,31,10] if words==8 else [8,30,9,31,10]
                    for j,reg in enumerate(regs):
                        code+=f'        put32g_live(dst216+{4*(words-j)},var_l{reg});\n'
                    out=18 if words==8 else 29
                    code+=f'''        var_i0=var_l2+4u;var_i2=var_l{out};
        var_i1=var_l21+var_i2;var_l{out}=var_i1;put32g_live(dst216+4,var_i1);'''
            head=f'''      {{u32 offset_live=var_l2-XBOX_primitive_PRIM_BASE;
      if({guard}){{
        uint8_t *dst216=arena216+offset_live;
        {code}'''
            refs.append(f'case {n}: {{\n{fixture(old)}\nreturn 1;}}')
            native.append(f'case {n}: {{\n{fixture(head)}\nreturn 1; }} return 0; }} }}')
            lines[start]=head+'\n      }else{\n'+lines[start]
            lines[start+length-1]+='\n      }}'
            break
    assert len(refs)==11,len(refs)
    for label,data in [('ref',refs),('native',native),('setup',setup)]:
        Path('host-build/native_emit_'+label+'.inc').write_text('\n'.join(data))
    print('PASS 11 verified primitive emitters with original scalar fallback')
    return '\n'.join(lines)
