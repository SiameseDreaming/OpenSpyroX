def inject(src):
    # Capture the three SZ inputs immediately before the original shadow sort
    # calculation combines them. Actor SZ is quarter scale, player SZ full scale.
    for name,indent,variables,args in [
        ('Actor',10,(21,20,18),'var_p1,var_l18,var_l20,var_l21'),
        ('Spyro',8,(18,33,25),'(var_l24+12)|1u,var_l25>>2,var_l33>>2,var_l18>>2')]:
        a,b,c=variables
        pad=' '*indent
        marker=('\n'+pad).join([f'var_i0 = var_l{a};',f'var_i1 = var_l{b};','var_i0 += var_i1;', 'var_l20 = var_i0;',f'var_i1 = var_l{c};'])
        lo=src.index('void w2c_spyro_ha_Draw'+name+('DropShadows' if name=='Actor' else 'DropShadow')+'(w2c_spyro* instance')
        hi=src.index('void w2c_spyro_Draw'+name+('DropShadows' if name=='Actor' else 'DropShadow')+'(w2c_spyro* instance',lo)
        assert src.count(marker,lo,hi)==1
        if name=='Actor':
            # t8 list entry -> actor, x/y at +12/+16, receiver height at +28.
            key='var_p1 = var_i0;\n      var_i0 = 0u;\n      var_i0 = i32_load_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory, (u64)(var_i0) + 528482308u);'
            assert src.count(key,lo,hi)==1
            j=src.index(key,lo,hi)
            src=src[:j]+'{extern void receiver_pause(unsigned,unsigned,unsigned,unsigned);receiver_pause(var_l30,var_l32,var_i0,var_l35);} '+src[j:]
            hi+=200
        i=src.index(marker,lo)
        src=src[:i]+f'extern void shadow_world(unsigned,unsigned,unsigned,unsigned); shadow_world({args});\n'+pad+src[i:]
    # Preserve billboard SZ before the guest pulls the two triangles six bins forward.
    lo=src.index('void w2c_spyro_ha_DrawWorldRotatingBillboards(w2c_spyro* instance')
    hi=src.index('void w2c_spyro_DrawWorldRotatingBillboards(w2c_spyro* instance',lo)
    mark='var_i0 = var_l30;\n      var_i1 = 5u;\n      var_i0 >>= (var_i1 & 31);\n      var_i1 = 4294967290u;'
    assert src.count(mark,lo,hi)==1
    i=src.index(mark,lo)
    src=src[:i]+'extern void glint_world(unsigned,unsigned); glint_world(var_l29,var_l30);\n      '+src[i:]
    assert src.count('begin_draw_native(&precision_live.motion);')==1
    src=src.replace('begin_draw_native(&precision_live.motion);','extern void reset_world(void);reset_world();begin_draw_native(&precision_live.motion);')
    for name,count in [('Sky',1),('SkyFogShaded',1),('ColorFill',2)]:
        key='      w2c_spyro_EmitPortal'+name+'(instance, var_i0'
        assert src.count(key)==count
        color='i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)var_i0)' if name=='ColorFill' else '0'
        mode={'ColorFill':1,'Sky':0,'SkyFogShaded':2}[name]
        # Stack matrices may be outside the emulated 2 MiB. Copy via checked wasm loads.
        capture='unsigned matrix277[5]={0}; '
        if not mode==1:
            capture+='for(unsigned j277=0;j277<5;j277++)matrix277[j277]=i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)var_i2+4*j277); '
        src=src.replace(key,'      '+capture+'extern int portal_world(unsigned,unsigned,unsigned,const unsigned*); if(!portal_world(var_l6,'+color+','+str(mode)+',matrix277)) '+key.strip())
    return src
