"""Specialize render memory by observed access pattern. Hints never grant access."""
import re
from hashlib import sha256

# Ordinals count only unstaged zero-displacement accesses, including scalar
# fallbacks. The digest pins their operation and operand order. S is scratch,
# R cached RAM and A the low or cached RAM aliases. No scene checks at runtime.
HINTS = {
    'x_wait_world': ('df55e6a8bde79a18', {
        'R': (8, 9, 10, 74, 77, 126, 129, 157, 242, 245, 312, 315),
        'S': (86, 87, 94, 95, 96, 130, 131, 132, 173, 174, 177, 178, 186, 187, 190, 191, 192, 197, 201, 265, 266, 267, 272),
        'A': (229, 231, 296),
    }),
    'x216_actors': ('071de415e1e23267', {
        'R': (16, 18, 20, 44, 48, 67, 104, 107, 142, 145, 159, 162, 194, 195, 196, 202, 203, 205, 207),
        'A': (38, 40, 42, 43, 47, 53, 54),
        'S': (45, 49, 52, 55, 56, 59, 83, 147),
    }),
    'x216_EmitSecondaryActorPrimitives': ('cac5ba0d4903ebae', {
        'A': (47, 53, 82, 83),
        'R': (49, 50, 51, 54, 84, 85, 86, 87, 99, 141, 235, 236, 247, 250, 264, 267),
        'S': (55, 88, 115, 116, 118, 119, 163, 164, 165),
    }),
    'x216_ha_BuildActorDrawList': ('55c5060d2deafdac', {
        'R': (1,),
    }),
    'x216_ha_RasterizeSpritePrimQueue': ('62e97d52c01a9fcb', {
        'S': (26, 27),
    }),
    'x216_ha_EmitSkyMesh': ('760f2d4e501bc3bc', {
        'S': (23,),
    }),
}

SITE = re.compile(r'(world216_|scratch223_)(load\w*)\((?:ram|scratch)216,(var_i\d+)\)'
                  r'|do \{ u32 off=var_i0-XBOX_primitive_PRIM_BASE; [^\n]+?else (compact216_(store\w*)\(var_i0,var_i1\)); \}while\(0\)')
DISPLACED = re.compile(r'(var_i\d+) = (?:xhot216|x107)_i32_load_default32\(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, \(u64\)\((var_i\d+)\) \+ (52848\d+)u\);')


def optimize(body, name, helpers):
    if name in HINTS:
        digest, groups = HINTS[name]
        sites = list(SITE.finditer(body))
        sequence = ' '.join(m[4] or m[0] for m in sites)
        assert sha256(sequence.encode()).hexdigest()[:16] == digest, name
        # Replace only the mapping at this exact instruction. An observation
        # cannot establish the backing, alignment or width of a later access.
        for group, ids in sorted(groups.items()):
            for i in ids:
                m = sites[i]
                assert m[1] != 'scratch223_'
                op = m[2] or m[5]
                helpers.add((group, op))
        hints = {i:g for g, ids in groups.items() for i in ids}
        for i in sorted(hints, reverse=True):
            m, group = sites[i], hints[i]
            ptr = 'scratch216' if group == 'S' else 'ram216'
            args = m[3] or 'var_i0,var_i1'
            call = f'region224_{group}_{m[2] or m[5]}({ptr},{args})'
            body = body[:m.start()] + call + body[m.end():]

    def displaced(m):
        dest, index, literal = m.groups()
        off = int(literal) - 0x1f800000
        assert 0 <= off <= 1020
        # Check the u32 index before forming the pointer. The original wide
        # wasm addition and checked trap path remain intact on every miss.
        return (f'if(scratch216 && {index}<=SPYRO_SCRATCH_SIZE-{off+4}u){{'
                f'u32 t; __builtin_memcpy(&t,scratch216+{off}u+{index},4); FORCE_READ_INT(t); {dest}=t;'
                f'}}else{{{m[0]}}}')
    body = DISPLACED.sub(displaced, body)
    if name != 'x_wait_world' and 'scratch216' in body:
        marker = '  uint8_t *ctx222='
        assert body.count(marker) == 1 and '*scratch216=' not in body
        body = body.replace(marker, '  uint8_t *scratch216=owner216?owner216->scratch:NULL;\n'+marker)
    return body


def definitions(helpers):
    out = []
    for group, op in sorted(helpers):
        ty = {'load':'u32','load16_u':'u16','load16_s':'s16','load8_u':'u8',
              'load8_s':'s8','store8':'u8','store16':'u16','store':'u32'}[op]
        size = 'SPYRO_SCRATCH_SIZE' if group=='S' else 'SPYRO_RAM_SIZE'
        # Masking bit 31 accepts only physical and cached RAM after the
        # full offset check. KSEG1, other ranges and straddles use compact216.
        off = {'R':'a-0x80000000u','S':'a-0x1f800000u','A':'a&0x7fffffffu'}[group]
        write = op.startswith('store')
        ret, args = ('void',',u32 value') if write else ('u32','')
        fast = (f'{ty} t=({ty})value; __builtin_memcpy(p+off,&t,sizeof t);' if write else
                f'{ty} t; __builtin_memcpy(&t,p+off,sizeof t); u32 v=(u32)t; FORCE_READ_INT(v); return v;')
        slow = f'compact216_{op}(a,value);' if write else f'return compact216_{op}(a);'
        out.append(f"""static inline __attribute__((always_inline)) {ret} region224_{group}_{op}(uint8_t *p,u32 a{args}){{
    u32 off={off};
    if(__builtin_expect(p && off<={size}-sizeof({ty}),1)){{ {fast} }}else{{ {slow} }}
}}""")
    return '\n'.join(out)+'\n'
