"""Specialize only non-yielding translated render functions with stable mappings."""
import re

def specialize221(source,names):
    # The fallback is the Xbox checked producer with all side effects,
    # detail overrides and precision hooks. Never fall back to a stock
    # untranslated entry which might lack a port-specific override.
    from native_regions import optimize, definitions
    helpers=set()
    total=0
    ranges=[]
    for name in names:
        a=source.index('static void '+name+'(w2c_spyro* instance, u32 var_p0, u32 var_p1) {')
        b=source.index('\n}',a)+2
        old=source[a:b]
        assert old.count('FUNC_PROLOGUE;')==old.count('FUNC_EPILOGUE;')==1
        assert 'CALL_INDIRECT' not in old and 'VSync(' not in old
        assert set(re.findall(r'w2c_spyro_(\w+)\(',old))<={'ha_gte_command','ha_bad_jump','ha_lwl','ha_lwr'}
        slow=old.replace('static void '+name+'(', 'static __attribute__((noinline,cold,minsize)) void slow221_'+name+'(')
        # Bind once, before the prologue. Failure precedes any guest writes,
        # call-depth change, statistics, or terrain scope. In the body the
        # compiler can now remove hundreds of redundant null checks.
        begin=old.index('  FUNC_PROLOGUE;')
        end=old.index('  uint8_t* const wasm_rt_local_memory_base',begin)
        bindings=old[begin:end]
        start='  FUNC_PROLOGUE;'+(' terrain_scope_live(1);' if name=='x_wait_world' else '')
        assert bindings.startswith(start)
        bindings=bindings[len(start):]
        assert 'bound216=bind_live' in bindings and 'owner216=x_direct_memory' in bindings
        bindings+='  uint8_t *ctx222=context_ptr_texture(owner216,var_p0);\n'
        missing='!ctx222 || !ram216 || !arena216 || !bound216'
        if name=='x_wait_world':missing+=' || !scratch216'
        selected=old[:begin]+bindings+f'''  if(__builtin_expect({missing},0)){{
    slow221_{name}(instance,var_p0,var_p1);
    return;
  }}
'''+start+'\n'+old[end:]
        # Index must fit before adding the unsigned wasm displacement. The
        # full wide fallback remains in place on a straddle or 32-bit carry.
        def direct(m):
            nonlocal total
            dest,op,idx,d,value=m.groups()
            d=int(d)
            ty={'load':'u32','load16_s':'s16','load16_u':'u16','load8_s':'s8',
                'load8_u':'u8','store':'u32','store8':'u8','store16':'u16'}[op]
            width=int(ty[1:])//8
            if not 0x80000000<=d<=0x80200000-width:return m[0]
            off=d-0x80000000
            ptr=f'ram216+{off}u+{idx}'
            if value:
                assert not dest
                action=f'{ty} word=({ty}){value}; __builtin_memcpy({ptr},&word,sizeof word);'
            else:
                assert dest
                action=f'{ty} word; __builtin_memcpy(&word,{ptr},sizeof word); u32 v=(u32)word; FORCE_READ_INT(v); {dest}=v;'
            total+=1
            return f'if({idx}<=SPYRO_RAM_SIZE-{off+width}u){{{action}}}else{{{m[0]}}}'
        selected=re.sub(r'(?:(var_i\d+) = )?xhot216_i32_(\w+)_default32\(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, \(u64\)\((var_i\d+)\) \+ (\d+)u(?:, (var_i\d+))?\);',direct,selected)
        # Collapse only literal accesses to the unchanged register context.
        # Loads and stores stay in place, even if the context aliases RAM.
        assert 'var_p0 = ' not in selected
        def reg222(m):
            head,op,d,value=m.groups()
            assert int(d) in range(4,136,4)
            if op=='load':
                assert not value and head.strip()=='var_i0 = var_p0;'
                return head+f'__builtin_memcpy(&var_i0,ctx222+{d},4); FORCE_READ_INT(var_i0);'
            assert value and op=='store'
            return head+f'__builtin_memcpy(ctx222+{d},&var_i1,4);'
        selected,k=re.subn(r'(var_i0 = var_p0;\s+(?:var_i1 = var_l\d+;\s+)?)(?:var_i0 = )?(?:xhot216|x107)_i32_(load|store)_default32\(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, \(u64\)\(var_i0\) \+ (\d+)u(, var_i1)?\);',reg222,selected)
        assert k==(55 if name=='x216_RasterizeSpyroModel' else 66),(name,k)
        if name=='x_wait_world':
            # A literal scratch base is a hint only. Always check the final
            # guest address after the translated 32-bit OR or addition.
            pattern=(r'((var_i\d+) = (52848\d+)u;\s+(var_i\d+) [|+]= \2;\s+'
                     r'\4 = )world216_(load(?:16_[su])?)\(ram216,\4\);')
            def scratch_read(m):
                head,_,base,addr,op=m.groups()
                assert 0x1f800000<=int(base)<0x1f800400
                return head+f'scratch223_{op}(scratch216,{addr});'
            selected,n=re.subn(pattern,scratch_read,selected)
            print('PASS terrain scratch reads',n)
            assert n==24,n
        selected=optimize(selected,name,helpers)
        # Keep the slow body text together so audits can check that stripping
        # the new specialization recovers exactly the old fallback.
        ranges.append((a,b,'/* cold221 begin */\n'+slow+'\n/* cold221 end */\n'+selected))
    for a,b,replacement in sorted(ranges,reverse=True):
        source=source[:a]+replacement+source[b:]
    print('PASS',len(names),'checked render bindings and',total,'displaced RAM sites')
    marker='#define X107_DEFINE_LOAD('
    assert source.count(marker)==1
    print('PASS scoped render hints',source.count('region224_'),'and displaced scratch reads',source.count('if(scratch216 && var_i'))
    return source.replace(marker,definitions(helpers)+marker)
