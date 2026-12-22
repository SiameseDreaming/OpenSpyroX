"""Instrument only the short Maximum tour, once per real gameplay draw."""
def insert217(src):
    at=src.index('\nvoid w2c_spyro_GamestateDraw(w2c_spyro* instance) {')
    last=src.index('\n}',at)
    body=src[at:last]
    trail='  w2c_spyro_DrawMotionTrailRibbons(instance);'
    assert body.count(trail)==1 and body.count('w2c_spyro_DrawSync(')==1
    assert 'w2c_spyro_VSync(' not in body.split(trail)[0]
    assert body.index(trail)<body.index('w2c_spyro_DrawSync(')
    assert 'var_Bfunc:;' in body and 'var_B0:;' in body
    body=body.replace(trail,trail+'''
  if (mid_active_stats) goto var_Bfunc;
  if (base_start_stats) { base_end_stats(); }''')
    for idx,name in enumerate(('ComposeFrameScene','SetupFrameOT','DrawPortalsAndSky'),6):
        call='  w2c_spyro_'+name+'(instance);'
        assert body.count(call)==1 and body.index(call)<body.index(trail)
        body=body.replace(call,f"""  {{
    uint64_t stage222=base_start_stats?timer_stats():0;
  {call}
    if(base_start_stats)cost_stats[{idx}]=(unsigned)(timer_stats()-stage222);
  }}""")
    ot='  w2c_spyro_Shim_DrawOTag(instance, var_i0);'
    assert body.count(ot)==1 and body.index(ot)>body.rindex('w2c_spyro_VSync(')
    body=body.replace(ot,'''  if(cost_stats)cost_stats[5]=0;
  uint64_t ot_start219=cost_stats?timer_stats():0;
'''+ot+'''
  if(cost_stats){cost_stats[4]=(unsigned)(timer_stats()-ot_start219);cost_stats=NULL;}''')
    # Set up definitions before the game loop so no generated function
    # requires an implicit declaration.
    draw='    w2c_spyro_GamestateDraw(instance);'
    assert src.count(draw)==1
    prefix='''
#include "game/interpolate.h"
static unsigned mid_active_stats;
static uint64_t base_start_stats;
static unsigned *cost_stats;
extern uint64_t timer_stats(void);
extern void base_end_stats(void);
static void try_mid_stats(w2c_spyro *, uint8_t *);
'''
    src=src[:at]+body+src[last:]
    mark='static void w2c_spyro_GamestateDraw(w2c_spyro*);'
    assert src.count(mark)==1
    src=src.replace(mark,mark+prefix)
    # Include every dispatch in a multi-buffer flush. The residual
    # covers walking, linking and masking plus outer call overhead.
    start=src.index('\nvoid w2c_spyro_Shim_DrawOTag(w2c_spyro* instance,')
    end=src.index('\n}',start)
    shim=src[start:end]
    dispatch='    w2c_spyro_DrawOTag(instance, var_i0);'
    assert shim.count(dispatch)==2
    shim=shim.replace(dispatch,'''    {
      uint64_t entered220=cost_stats?timer_stats():0;
      w2c_spyro_DrawOTag(instance, var_i0);
      if(cost_stats)cost_stats[5]+=(unsigned)(timer_stats()-entered220);
    }''')
    src=src[:start]+shim+src[end:]
    src=src.replace(draw,'    if(spectator_live)try_mid_stats(instance,wasm_rt_local_memory_base);\n'+draw)
    return src+'\n#include "native_guest_mid.inc"\n'
