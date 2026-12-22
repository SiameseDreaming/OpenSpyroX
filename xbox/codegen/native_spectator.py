"""Apply the same fly-through hooks to the host game and Xbox guest."""
def instrument(result):
    from native_detail import detail216
    result=detail216(result)
    result=prop_order216(result)
    result=visual216(result)
    tick='    w2c_spyro_GamestateUpdate(instance);'
    # The native loader, audio pumps, actor dispatch and world animations stay
    # in GamestateUpdate. A bench-only spectator replaces player travel and
    # the follow camera, using the game's visibility lookup at the actual eye.
    draw='    w2c_spyro_GamestateDraw(instance);'
    assert result.count(draw)==result.count(tick)==1
    result=result.replace(tick,'''    extern unsigned tour_enabled_live, actions_enabled_live, spectator_live;
        extern unsigned bench_before_live(void);
        extern void tour_fail_live(unsigned);
        unsigned target216=(tour_enabled_live || actions_enabled_live)?bench_before_live():0;
        if(target216){
          if(!w2c_spyro_native_warp_0(instance,target216))tour_fail_live(3);
        }else w2c_spyro_GamestateUpdate(instance);''')
    result=result.replace(draw,'''    extern unsigned spectator_live,drive_live; extern void tour_drawn_live(void),action_drawn_live(void);
        if(spectator_live || drive_live==1){
          i32_store_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory,
              (u64)*instance->w2c_GOT0x2Emem_g_nFrameStep,2u);
        }
    '''+draw+'''
        if(spectator_live)tour_drawn_live();else if(drive_live)action_drawn_live();''')
    a=result.index('\nvoid w2c_spyro_GamestateUpdate(w2c_spyro* instance')
    b=result.index('\n}',a)
    body=result[a:b]
    for routine in ('TickSpyroGameplayFrame','UpdateHudCounters'):
        mark='  w2c_spyro_'+routine+'(instance);'
        assert mark in body
        body=body[:body.rindex(mark)]+'  if(!spectator_live)'+body[body.rindex(mark)+2:]
    mark='  w2c_spyro_UpdateCameraFrame(instance);'
    i=body.rindex(mark)
    assert 'w2c_spyro_ComputeBillboardBasisVectors' in body[i-160:i]
    body=body[:i]+'''  if(spectator_live){
        extern void tour_pose_live(void);
        tour_pose_live();
        u32 eye=*instance->w2c_GOT0x2Emem_g_anCameraPos;
        u32 zone=0xffffffffu;
        if(w2c_spyro_FindWorldFloorBelowPoint(instance,eye)){
          zone=i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,
                 (u64)*instance->w2c_GOT0x2Emem_g_nWorldFloorVisZone);
          if(zone>=i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,
                 (u64)*instance->w2c_GOT0x2Emem_g_nVisZoneCount))zone=0xffffffffu;
        }
        i32_store_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,
                 (u64)*instance->w2c_GOT0x2Emem_g_nCameraVisZone,zone);
      }else'''+body[i:]
    result=result[:a]+'\nextern unsigned spectator_live;'+body+result[b:]
    a=result.index('\nvoid w2c_spyro_GamestateDraw(w2c_spyro* instance')
    b=result.index('\n}',a)
    body=result[a:b]
    lists='  w2c_spyro_BuildRenderEntityLists(instance);'
    assert body.count(lists)==1
    body=body.replace(lists,lists+'\n  if(spectator_live){extern void tour_entities_live(void);tour_entities_live();}')
    mark='  w2c_spyro_EnqueueHudSprites(instance);'
    assert body.count(mark)==1
    result=result[:a]+'\nextern unsigned spectator_live;'+body.replace(mark,'  if(!spectator_live)'+mark.strip())+result[b:]
    print('PASS spectator camera, normal actor tick, native warp and one tag per gameplay draw')
    return result

def prop_order216(result):
    """Hook the checked actor rotation loads in both forms of each draw loop."""
    import re
    start=result.index('\nvoid w2c_spyro_ComposeFrameScene(w2c_spyro* instance')
    end=result.index('\n}',start)
    body=result[start:end]
    mark='  w2c_spyro_BuildActorDrawList(instance);'
    assert body.count(mark)==1
    body=body.replace(mark,'  extern void begin_depth_live(void); extern unsigned underside_live;\n  begin_depth_live();\n'+mark)
    result=result[:start]+body+'\n  underside_live=0;'+result[end:]
    count=0
    for routine in ('BuildActorDrawList','BuildSecondaryActorDrawList','RasterizeSpritePrimQueue'):
        sprite=routine.startswith('Rasterize')
        actor,dest=('var_l4','var_l32') if sprite else ('var_l2','var_l20')
        for prefix in ('w2c_spyro_', 'x216_'):
            marker='void '+prefix+'ha_'+routine+'(w2c_spyro* instance'
            start=result.find(marker)
            if prefix=='x216_' and start<0:
                assert 'x216_ha_BuildActorDrawList(' not in result
                continue
            assert start>=0
            end=result.index('\n}',start)
            body=result[start:end]
            # Preserve the existing load and checks. The high byte is a signed
            # ordering-table bias. The low three bytes contain the rotation.
            pattern=(r'var_i0 = '+actor+r';\s+var_i1 = 68u;\s+var_i0 \+= var_i1;\s+'
                     r'var_i0 = (?:compact216_load|(?:xhot216_)?i32_load_default32)\([^;]*\);\s+'
                     +dest+r' = var_i0;')
            def wrap(m):
                return (m[0][:-len(dest+' = var_i0;')]+
                        '{ extern unsigned underside_live,prop_depth_live(unsigned,unsigned); '
                        'if(underside_live)var_i0=prop_depth_live('+actor+',var_i0); }\n      '+dest+' = var_i0;')
            body,n=re.subn(pattern,wrap,body)
            assert n==(2 if sprite else 1),(prefix,routine,n)
            count+=n
            result=result[:start]+body+result[end:]
    print('PASS main, secondary and sprite draw priority loads',count)
    return result

def visual216(src):
    """Read the game's sign distance and final projected point of each packed batch."""
    import re
    sign='    var_i1 = 12288u;\n    var_i2 = 11264u;\n    var_i3 = var_l1;'
    assert src.count(sign)==6
    for m in re.finditer(re.escape(sign),src):
        assert 'w2c_spyro_ApproxDist2D(instance, var_i0, var_i1)' in src[m.start()-200:m.start()]
        assert ' + 72u)' in src[m.end():m.end()+180]
    src=src.replace(sign,'''    { extern unsigned hub_probe_live; extern void sign_probe_live(unsigned,unsigned);
      if(hub_probe_live)sign_probe_live(var_l1,var_i0); }
'''+sign)
    fast='static void x_wait_world(w2c_spyro* instance' in src
    start=src.index('static void x_wait_world(w2c_spyro* instance' if fast else 'void w2c_spyro_ha_RenderWorldChunks(w2c_spyro* instance')
    end=src.index('\n}',start)
    body=src[start:end]
    # The end address is stable across neighbouring camera keys. Keep the
    # four paths separate. Xbox fast and checked fallback join at this label.
    for n,addr in [(32,'var_l8'),(34,'var_l33'),(79,'var_l4+var_l18'),(81,'var_l30+var_l18')]:
        mark=f'projected216_{n}:;' if fast else 'goto var_L%d;}'%n
        assert body.count(mark)==1
        body=body.replace(mark,mark+f'''
        {{ extern unsigned vertex_probe_live;
           if(vertex_probe_live)sample_xy216(instance,{n}u,{addr}); }}''')
    # Use wasm2c's checked loads for the exact GTE output and reciprocal ROM.
    # The command has already updated IR, SXY and SZ. No FIFO writes.
    helper=r'''
static void sample_xy216(w2c_spyro *instance,u32 path,u32 end){
    extern void projected_point_live(unsigned,unsigned,unsigned,unsigned,unsigned,unsigned);
    uint8_t* const wasm_rt_local_memory_base=(instance->w2c_env_memory)->data;
    uint64_t wasm_rt_local_memory_size=(instance->w2c_env_memory)->size;
    u64 base=*instance->w2c_env_0x5F_memory_base;
    u64 p=base+78496u;
#define VREAD216(off) i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,p+(off))
    unsigned xy=VREAD216(46),z=VREAD216(60)&65535u,h=VREAD216(200)&65535u;
    int x=(int16_t)xy,y=(int16_t)(xy>>16);
    if(!h || h>=2*z || x<0 || x>=512 || y<8 || y>=232)return;
    unsigned shift=__builtin_clz(z)-16,d=z<<shift;
    unsigned u=257u+i32_load8_u_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,base+4976u+((d-32704u)>>7));
    d=(33554560u-d*u)>>8;
    d=(128u+d*u)>>8;
    u64 q=(((u64)(h<<shift)*d)+32768)>>16;
    if(q>=131071u)return;
    unsigned ir=VREAD216(32);
    int64_t fx=(int64_t)(int16_t)ir*(int64_t)q,fy=(int64_t)(int16_t)(ir>>16)*(int64_t)q;
    if((int64_t)(int32_t)VREAD216(192)+(fx>>16)!=x ||
       (int64_t)(int32_t)VREAD216(196)+(fy>>16)!=y)return;
    projected_point_live(path,end,xy,z,(uint16_t)fx,(uint16_t)fy);
#undef VREAD216
}
'''
    return src[:start]+helper+body+src[end:]
