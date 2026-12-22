from pathlib import Path
src=Path('host-build/guest_projection_timed.c').read_text()
menu_call="  w2c_spyro_NativeMenuBackdrop(instance);"
assert src.count(menu_call)==1
src=src.replace(menu_call,"  { extern int nativeBackdrop_pause(void); if(!nativeBackdrop_pause()) w2c_spyro_NativeMenuBackdrop(instance); }")
# With a published native frame, preserve the VRAM backup, CLUT upload and
# pacing anchor. Skip the duplicate world draw, two waits and four conversions.
entry=src.index('void w2c_spyro_PauseMenu_Draw(w2c_spyro* instance)')
draw=src.index('  w2c_spyro_BuildRenderEntityLists(instance);',entry)
backup=src.index('  var_i0 = var_l0;\n  var_j1 = 63332969271525888ull;',draw)
strip=src.index('  var_i0 = var_l0;',src.index('w2c_spyro_StoreImage(',backup))
clut=src.index('  var_i0 = var_l0;\n  var_j1 = 281612430344704ull;',strip)
assert src[draw:backup].count('w2c_spyro_VSync(')==2
assert src[strip:clut].count('w2c_spyro_ConvertRGB15ToLuma8(')==4
assert 'var_l2 =' in src[backup:strip]
src=(src[:draw]+'  extern int useSavedPause_pause(void); int savedPause291=useSavedPause_pause();\n  if(!savedPause291){\n'
     +src[draw:backup]+'  }\n'+src[backup:strip]+'  if(!savedPause291){\n'
     +src[strip:clut]+'  }\n'+src[clut:])
# Enter the normal first menu draw in this same call. Keep frame 1 for
# the menu animation and the normal VSync yield after DrawOTag.
entry=src.index('void w2c_spyro_PauseMenu_Draw(w2c_spyro* instance)')
pos=src.index('  goto var_B0;\n  var_B1:;',entry)
assert 'var_i1 = w2c_spyro_VSync(instance, var_i1);' in src[entry:pos]
src=src[:pos]+"""
  if(savedPause291){
    i32_store_default32(wasm_rt_local_memory_base, wasm_rt_local_memory_size, instance->w2c_env_memory,
      (u64)(*instance->w2c_GOT0x2Emem_g_nMenuDrawFrames), 1u);
    goto var_B1;
  }
"""+src[pos:]
for name,sky in [('RenderWorldChunks',0),('EmitSkyMesh',1)]:
    start=src.index('void w2c_spyro_'+name+'(w2c_spyro* instance')
    i=src.index('FUNC_PROLOGUE;',start)+len('FUNC_PROLOGUE;')
    assert i-start<300
    src=src[:i]+f' extern int bypass_world(unsigned); if(bypass_world({sky})){{ FUNC_EPILOGUE; return; }}'+src[i:]
src=src.replace('#include "precision_precision.h"',r"""
static unsigned short starts_pause[2][128];
#define X_matched_MATCHED_ACTOR(o,cur,old) do { \
    if(!(o)->sprite && precisionLayer_pause<2) \
        starts_pause[precisionLayer_pause][(cur)-(o)->items[(o)->bank]]=(old)->start+1; \
} while(0)
static unsigned precisionLayer_pause=2;
#include "precision_precision.h"
#include "renderer/model.h"
""",1)
needle="  if(x_wait_fast){x216_ha_LinkOTPrimitives(instance,var_p0,var_p1); return;}"
assert src.count(needle)==1
src=src.replace(needle,"  extern void bins_world(void); bins_world();\n"+needle)
from inject import inject
src=inject(src)
key="precision_tag_live(var_l2,var_l12,var_l5,var_l7);"
assert src.count(key)==1
src=src.replace(key,key+" extern void packet_world(unsigned,unsigned,unsigned);packet_world(var_l2,var_l5,var_l7);")
key="unsigned target216=(tour_enabled_live"
assert src.count(key)==1
src=src.replace(key,"extern void benchStep_scene(void); benchStep_scene(); "+key)
key="  TIME_live(BuildCameraViewMatrix);"
assert src.count(key)==1
src=src.replace(key,key+" extern void benchView_scene(void);benchView_scene();")
src=src.replace("uint64_t tick_live=x_gte_profile?", "extern unsigned profile_profile,measure_measure,stages_profile[8]; uint64_t tick_live=(profile_profile||measure_measure||x_gte_profile)?")
for i in range(8):
    key=f"if(tick_live && epoch_live==before216)stage_cycles_live[{i}]+=(unsigned)(xbox_timing_read_tsc()-tick_live);"
    assert src.count(key)==1
    src=src.replace(key, key.split("stage_cycles")[0]+"{ unsigned dt=(unsigned)(xbox_timing_read_tsc()-tick_live); if(x_gte_profile)stage_cycles_live[%d]+=dt; if(profile_profile||measure_measure)stages_profile[%d]+=dt; }"%(i,i))
# Specialize the exact same lookup used for motion so probing stays identical.
header=Path('precision_precision.h').read_text()
fn=header[header.index('static inline void model_point_live('):header.index('static inline unsigned find_audio(')]
fn=fn.replace('model_point_live(', 'point_sky(').replace('unsigned fy){','unsigned fy,unsigned sz278,unsigned shift278,const uint8_t *source291){')
fn=fn.replace('if(precision_live.motion.disabled_native)return;', 'if(slot<4096){project_measure(layer,slot,xy,fx,fy); if(enabled_world)store_sky(layer,slot,sz278,shift278);} if(precision_live.motion.disabled_native)return;')
# Only merge duplicate XY projections with compatible depths and subpixels.
fn=fn.replace('points[k]=fresh || prior==value?value:(key<<10)|1023u;', '''if(fresh || prior==value)points[k]=value;
                else {
                    unsigned old=prior&1023u, l=layer-PRIMARY_live;
                    unsigned z=shift278<=6?(sz278<<(layer==PLAYER_live?0:shift278))>>2:0;
                    unsigned prev=modelZ_world[l][k];
                    if(enabled_world && old!=1023 && z && prev &&
                       z+4>=prev && prev+4>=z &&
                       (unsigned)((old&31)+4-qx)<=8 && (unsigned)((old>>5)+4-qy)<=8){
                        fx=(old&31)*4096u; fy=(old>>5)*4096u;
                        if(fx==65536)fx--; if(fy==65536)fy--;
                    }else points[k]=(key<<10)|1023u;
                }''')
fn=fn.replace('const uint8_t *source291){','const uint8_t *source291,const int *cam291,const uint8_t *regs291){')
fn=fn.replace('if(precision_live.motion.disabled_native)return;', 'if(enabled_world)native_pause(layer,slot,xy,fresh,cam291,regs291); if(precision_live.motion.disabled_native)return;')
for layer,entry,cursor in [(2,'var_l10','var_l33'),(3,'var_l46','var_p1')]:
    key=f'draw_actor_pacing({layer},{entry});'
    assert src.count(key)==2
    src=src.replace(key,key+f' if(enabled_world)actorRange_pause(&geo_pause[{layer-2}],{cursor});')
for l in (2,3,4):
    key=f'model_begin_live({l},dbg_cursor_live());'
    assert src.count(key)==1
    src=src.replace(key,key+f' begin_pause({l-2});')
assert 'store_sky' in fn
mark='#include "renderer/model.h"'
fn=fn.replace('if(layer==PLAYER_live)track_motion(track,slot,xy,fx,fy,fresh);','''remember_pause(layer-PRIMARY_live,track,slot,source291);
    if(layer==PLAYER_live){
        if(slot<4096)track->delta[slot]=0;
        track->valid=0;
        track_motion(track,slot,xy,fx,fy,fresh);
    }''')
src=src.replace(mark,mark+'\n#define WORKER_pause\n#include "renderer/history.h"\n'+fn)
key='model_finish_live(dbg_cursor_live());'
assert src.count(key)==3
src=src.replace(key,'{ unsigned layer291=precision_live.producer; '+key+' finish_pause(layer291); }')
geo=Path('precision_geometry.h').read_text()
key='        }\n#ifdef X_live_SUBPIXEL\n        if(!kind'
assert geo.count(key)==1
geo=geo.replace('#pragma once','').replace(key,'''            if(kind && precision_live.producer && div<131071 && sz<65535)
                point_sky(s32g_live(p+38+4*i),div*(unsigned)ir[0],div*(unsigned)ir[1],sz,((uint32_t)s32g_live(p+148)>>8)&255,v);
'''+key)
a=geo.index('            if(kind && precision_live.producer')
b=geo.index('        put32g_live(p+50',a)
geo=geo[:a]+'''            if(precision_live.producer && div<131071 && sz<65535){
                int camera[3];
                if(enabled_world)for(unsigned j=0;j<3;j++)camera[j]=ir[j]*4096+(int)fraction291[j];
                point_sky(s32g_live(p+38+4*i),div*(unsigned)ir[0],div*(unsigned)ir[1],sz,
                         ((uint32_t)s32g_live(p+148)>>8)&255,v,camera,p);
            }
        }
'''+geo[b:]
geo=geo.replace('int ir[3],z=0;', 'int ir[3],z=0; unsigned fraction291[3];').replace('int mac=(cmd&524288)', 'fraction291[j]=(unsigned)dot&4095; int mac=(cmd&524288)')
src=src.replace('#include "precision_geometry.h"',geo)
key='#include "raster_profile.h"'
src=src.replace(key,key+'\n#include "renderer/profile.h"')
for i,names in enumerate(['Level0_UpdateActors LevelId0_UpdateActors','TickSpyroGameplayFrame TickSpyroFrameNoInput','UpdateCameraFrame','FindWorldFloorBelowPoint FindGroundHeightBelow CheckLineOfSightSegment','TickWorldChunkAnimations','TickActiveSoundVoices TickSpuPerFrame TickCdMusicStream','BuildActorDrawList BuildSecondaryActorDrawList','EmitActorDrawList EmitSecondaryActorPrimitives','RasterizeSpyroModel','DrawActorDropShadows DrawSpyroDropShadow','RasterizeSpritePrimQueue','TickSpyroAnimStateMachine']):
    for name in names.split():
        start=src.index(' w2c_spyro_'+name+'(w2c_spyro* instance')
        pos=src.index('{',start)+1
        assert pos-start<200
        src=src[:pos]+f' TIME_sky({i});'+src[pos:]
key="glyph_pacing(var_l4,var_l6);"
assert src.count(key)==2
src=src.replace(key,key+" {extern void spriteCursor_pause(unsigned,unsigned);spriteCursor_pause(var_l4,var_l6);}")
for command in ['run216_RTPS(instance, bound216);','w2c_spyro_ha_gte_command(instance, var_i0);']:
    key='spriteCursor_pause(var_l4,var_l6);} var_L16: \n        var_i0 = var_l18;\n        var_l31 = var_i0;\n        var_L18: \n          var_i0 = 1572865u;\n          '+command
    assert src.count(key)==1
    src=src.replace(key,key+' {extern void vertexGem_pause(const uint8_t *);vertexGem_pause(bind_live(instance,2));}')
lo=src.index('void w2c_spyro_ha_DrawWorldSparkleParticles(w2c_spyro* instance')
hi=src.index('void w2c_spyro_DrawWorldSparkleParticles(w2c_spyro* instance',lo)
part=src[lo:hi]
a='var_i1 = var_l22;\n      var_i2 = 7u;'
b='var_i0 = var_l2;\n        var_i1 = 28u;\n        var_i0 += var_i1;'
assert part.count(a)==part.count(b)==1
part=part.replace('FUNC_PROLOGUE;', 'FUNC_PROLOGUE; unsigned particleZ291=0;',1).replace(a,'particleZ291=var_l22>>2; '+a).replace(b,'{extern void particle_pause(unsigned,unsigned);particle_pause(var_l2,particleZ291);} '+b)
src=src[:lo]+part+src[hi:]
# RasterizeEmitList class 0: the distant return-home spiral emits a
# two-pixel line, not a sparkle triangle. Keep SZ before bin quantization
# and publish only after the emitter's final rejection branch.
lo=src.index('void w2c_spyro_ha_RasterizeEmitList(w2c_spyro* instance')
hi=src.index('void w2c_spyro_RasterizeEmitList(w2c_spyro* instance',lo)
part=src[lo:hi]
a='var_B45:;\n      var_i0 = var_l3;\n      var_i1 = 5u;'
b='var_B46:;\n      var_i0 = var_l24;'
assert part.count(a)==part.count(b)==1
part=part.replace('FUNC_PROLOGUE;', 'FUNC_PROLOGUE; unsigned dotZ291=0;',1).replace(a,a+' dotZ291=var_l3;').replace(b,b+' {extern void dot_pause(unsigned,unsigned);dot_pause(var_l4,dotZ291);}')
src=src[:lo]+part+src[hi:]
# The fast emitters already bind RAM and the primitive arena for their
# whole non-yielding span. OT links in RAM otherwise visit compact_ptr_live
# and repeat the global ownership and address checks on every write.
for emitter in ('x216_actors','x216_EmitSecondaryActorPrimitives'):
    a=src.index('static void '+emitter+'(w2c_spyro* instance')
    b=src.index('\n}',a)
    part=src[a:b]
    assert '!ctx222 || !ram216 || !arena216 || !bound216' in part
    for width,suffix in [(4,''),(2,'16'),(1,'8')]:
        slow='else compact216_store'+suffix+'(var_i0,var_i1);'
        assert slow in part
        part=part.replace(slow,
            'else if(var_i0-0x80000000u<=SPYRO_RAM_SIZE-%du){ u%d value292=(u%d)var_i1; '
            '__builtin_memcpy(ram216+(var_i0-0x80000000u),&value292,%d); }'%(
            width,8*width,8*width,width)+slow)
    src=src[:a]+part+src[b:]
# Time only gaps outside the eight scene stages. Never time across VSync.
for j,(first,last) in enumerate([
    ('if(!spectator_live)w2c_spyro_EnqueueHudSprites(instance);','w2c_spyro_DrawDemoModeOverlay(instance);'),
    ('w2c_spyro_DrawFullscreenTint(instance, var_i0, var_i1, var_i2, var_i3);','w2c_spyro_DrawMotionTrailRibbons(instance);'),
    ('var_i0 = w2c_spyro_PutDispEnv(instance, var_i0);','var_i0 = w2c_spyro_PutDispEnv(instance, var_i0);'),
    ('var_i0 = w2c_spyro_PutDrawEnv(instance, var_i0);','var_i0 = w2c_spyro_PutDrawEnv(instance, var_i0);')]):
    a=src.index(first,src.index('stages_profile[1]+=dt'))
    b=src.index(last,a)+len(last)
    assert b-a<3000 and 'VSync(' not in src[a:b]
    src=src[:a]+f'uint64_t gap293_{j}=measure_measure?xbox_timing_read_tsc():0;\n  '+src[a:b]+f'\n  if(gap293_{j}){{extern unsigned gaps_dual[4]; gaps_dual[{j}]+=(unsigned)(xbox_timing_read_tsc()-gap293_{j});}}'+src[b:]
# Only the opt-in tour changes the original story dispatcher.
for old,new in [
    ('}else w2c_spyro_GamestateUpdate(instance);','}else { extern void advance_render(void); advance_render(); w2c_spyro_GamestateUpdate(instance); }'),
    ('  w2c_spyro_DispatchSpecialCutscene(instance);','  { extern int nextFilm_render(void); if(!nextFilm_render())w2c_spyro_DispatchSpecialCutscene(instance); }')]:
    assert src.count(old)==1
    src=src.replace(old,new)
assert "wasm2c_spyro_min_env_memory = 24;" in src, "Review 4 MiB module backing for new guest"
out=Path('host-build/guest_renderer_timed.c')
if not out.exists() or out.read_text()!=src:out.write_text(src)
