"""Instrument only the four portal emission calls in the translated draw routine."""
from pathlib import Path
import re

def instrument(src, cursor):
    if cursor=="dbg_cursor_live" or "static int cheats_update216(" in src:
        from precision_flight import install
        src=install(src)
        from precision_graphics import install as graphics
        src=graphics(src)
    # Credits draw their own world outside SetupFrameOT. Scope Maximum
    # to that call only, preserving title and movie draw distances.
    a=src.index('void w2c_spyro_Credits_Draw(w2c_spyro* instance')
    b=src.index('\n}',a)
    credits=src[a:b]
    begin='(void)world_begin_live(var_i0);'
    end='world_end_live(0);'
    assert credits.count(begin)==credits.count(end)==1
    credits=credits.replace(begin,begin+' lod216=98304u;').replace(end,'world_end_live(lod216); lod216=0;')
    src=src[:a]+credits+src[b:]
    start=src.index('void w2c_spyro_DrawPortalsAndSky(w2c_spyro* instance) {')
    end=src.index('\n}',start)
    body=src[start:end]
    def emit(m):
        # Read the silhouette actually used for this pass. The sky pass
        # can be two pixels wider than the preceding colour fill.
        adjust="""
      if(precision_live.portal_count==prior239+1){
          Ring_sync *ring=&precision_live.rings_sync[prior239];
          u64 addr=*instance->w2c_GOT0x2Emem_g_aPortalRingScreenPts;
          int cx=0,cy=0;
          for(unsigned j=0;j<ring->n;j++){
              cx+=ring->point[j].x;cy+=ring->point[j].y;
          }
          if(ring->n){cx/=ring->n;cy/=ring->n;}
          for(unsigned j=0;j<ring->n;j++){
              int x=(int)i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,addr+12*j);
              int y=(int)i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,addr+12*j+4);
              Edge_sync *e=ring->point+j;
              if((unsigned)x-(unsigned)e->x+2<=4 && (unsigned)y-(unsigned)e->y+2<=4){
                  e->fx=expand_precision(e->x,cx,x,e->fx);
                  e->fy=expand_precision(e->y,cy,y,e->fy);
                  e->x=(int16_t)x;e->y=(int16_t)y;
              }
          }
          plane_precision(ring);
      }"""
        return '''{
      unsigned lo233=CURSOR(),prior239=precision_live.portal_count;
      unsigned bin233=i32_load_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory,
          (u64)(*instance->w2c_GOT0x2Emem_g_nPortalOtDepthBin));
      CALL
      portal_frame(lo233,CURSOR(),bin233); ADJUST
    }'''.replace('ADJUST',adjust).replace('CURSOR',cursor).replace('CALL',m[0])
    body,n=re.subn(r'w2c_spyro_EmitPortal(?:Sky(?:FogShaded)?|ColorFill)\(instance, [^;]+;',emit,body)
    assert n==4,n
    body=body.replace('  FUNC_PROLOGUE;', '  FUNC_PROLOGUE;\n  precision_live.portal_count=0;')
    assert 'portal_count=0' in body
    # The PS1 portal colour fill starts from two triangles covering 0..512.
    # Replace only that six-word seed during its non-yielding call.
    seed="""{
      u32 old234[6],addr234=0x8006cb8cu;
      const u32 seed234[6]={0,512,0xf00200,0,0xf00200,0xf00000};
      int use234=1;
      for(unsigned j=0;j<6;j++){
          old234[j]=i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)addr234+4*j);
          if(old234[j]!=seed234[j])use234=0;
      }
      if(use234){
          ++precision_live.fill_sync;
          for(unsigned j=0;j<6;j++)
              i32_store_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)addr234+4*j,
                 (old234[j]&0xffff0000u)|((old234[j]&65535u)?622u:65426u));
      }
      w2c_spyro_EmitPortalColorFill(instance, var_i0);
      if(use234)for(unsigned j=0;j<6;j++)
          i32_store_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)addr234+4*j,old234[j]);
    }"""
    fill='w2c_spyro_EmitPortalColorFill(instance, var_i0);'
    assert body.count(fill)==2
    body=body.replace(fill,seed)
    point='w2c_spyro_ProjectWorldPointGTE(instance, var_i0, var_i1, var_i2);'
    assert body.count(point)==1 and 'var_i1 = var_l1;' in body
    body=body.replace(point,point+'''
      sample_sync(instance,0,(var_l1-32u)/12u,
          i32_load_default32(wasm_rt_local_memory_base,wasm_rt_local_memory_size,instance->w2c_env_memory,(u64)var_i0+8u));''')
    body=body.replace('precision_live.portal_count=0;', 'precision_live.portal_count=0;precision_live.live_sync.n=0;')
    src=src[:start]+body+src[end:]
    src=src.replace('begin_draw_native(&precision_live.motion);','begin_draw_native(&precision_live.motion); precision_live.portal_count=0;')
    for name in ('precision','geometry','project','uv'):
        src=src.replace(f'native_{name}.h',f'precision_{name}.h')
    include='#include "precision_sample.inc"\n'
    mark='void w2c_spyro_DrawPortalsAndSky(w2c_spyro* instance) {'
    src=src.replace(mark,include+mark)
    if cursor=="dbg_cursor_live":
        view='w2c_spyro_native_set_view_0(instance,0u-pad,512u+pad,0u);'
        assert src.count(view)==1
        src=src.replace(view,view.replace('pad,0u','pad,pad?24u:0u'))
        pattern=r'(var_L84: *\n\s*var_i0 = 1572865u;\s*run216_RTPS\(instance, bound216\);)(.{1,12000}?1572865u;\s*run216_RTPS\(instance, bound216\);)'
        src,n=re.subn(pattern,lambda m:m[1]+' if(precision_live.collect)sample_sync(instance,0,~0u,0);'+m[2]+' if(precision_live.collect)sample_sync(instance,1,~0u,0);',src,flags=re.S)
        assert n==2,n
    else:
        # The first standard projection site serves both far loop variants.
        first='if(precision_live.collect)sample_xy216(instance,0,0);'
        assert src.count(first)==7
        src=src.replace(first,'if(precision_live.collect)sample_xy216(instance,0,2);',1)
        src=src.replace('else remember_z_audio(xy,fx,fy,z);','else remember_z_audio(xy,fx,fy,distance_precision(z,end));')
        # Native camera harness mirrors the near-loop scale flag.
        a=src.index('var_L84:',src.index('void w2c_spyro_ha_RenderWorldChunks(w2c_spyro* instance'))
        b=src.index('var_L166:',a)
        calls=iter((0,1))
        mid,n=re.subn(r'1572865u;\s+w2c_spyro_ha_gte_command\(instance, var_i0\);',lambda m:m[0]+f' if(precision_live.collect)sample_sync(instance,{next(calls)},~0u,0);',src[a:b])
        assert n==2
        src=src[:a]+mid+src[b:].replace('if(precision_live.collect)sample_xy216(instance,0,0);','if(precision_live.collect)sample_sync(instance,var_l33,~0u,0);')
    return src

if __name__=='__main__':
    base=Path('host-build/guest_native_timed.c').read_text()
    target=Path('host-build/guest_precision_timed.c')
    data=instrument(base,'dbg_cursor_live')
    if not target.exists() or target.read_text()!=data:target.write_text(data)
