"""Replace only the verified loop bodies of the Xbox translation."""
from hashlib import sha256
def lists222(src,native=False):
    marker='#include "native_world.h"'
    if native:
        src=marker+'\n'+src
        src=src.replace(marker, '#include "direct_direct.h"\n'+marker)
    assert src.count(marker)==1
    src=src.replace(marker,marker+'\n#include "native_lists.h"')
    for name,width,digest in (
        ('FillWord',4,'1876c9ad4d8222bfacb5bbcbebe0679365eaf066bc0dbbe5acbbe69f244f3265'),
        ('FillBlock16',16,'30978fa780f9fcc136713d9a5675e2da6b54f6811f05dcbe7a4d1f1b6df53050')):
        a=src.index('  var_L0:',src.index('void w2c_spyro_'+name+'(w2c_spyro* instance'))
        b=src.index('    if (var_i0) {goto var_L0;}',a)
        assert sha256(src[a:b].replace('xot216_i32_', 'i32_').encode()).hexdigest()==digest
        # Only handle normal return. Preserve the unusual PC re-entry.
        src=src[:a]+f'''#ifdef X222_LISTS
  if(var_l34 && clear_list_texture(var_p0,var_p1,var_p2,{width}u)){{
    var_p0+=var_p2;
    var_p2=var_p0-{width}u;
    goto list_done222;
  }}
#endif
'''+src[a:]
        end=src.index('\n',src.index('    if (var_i0) {goto var_L0;}',a))
        src=src[:end]+'\n#ifdef X222_LISTS\n  list_done222:;\n#endif'+src[end:]
    a=src.index('        var_L10:',src.index('_ha_LinkOTPrimitives(w2c_spyro* instance'))
    b=src.index('        var_B9:',a)
    assert sha256(src[a:b].replace('xot216_i32_', 'i32_').encode()).hexdigest()=='9f114ef18f371ec9a340315202384de8861421786e300055356cb870fb09de4f'
    src=src[:a]+'''        if(link_list_texture(var_l35,&var_l37,&var_l38,&var_l36,&var_l34,&var_p1))goto var_B9;
'''+src[a:]
    if native:
        src=src.replace(marker,'')
        src=src.replace('    base_live=p;',"""    base_live=p;
    if(getenv("NO_PROBE")){
        static SpyroMemory owner222;
        owner222.ram=p+0x80000000u;
        x_direct_memory=x_live_prim_owner=&owner222;
        x_live_prim_buffer=p+XBOX_primitive_PRIM_BASE;
    }""")+'\nSpyroMemory *volatile x_direct_memory;SpyroMemory *x_live_prim_owner;uint8_t *x_live_prim_buffer;\n'
    return '#define X222_LISTS 1\n'+src
