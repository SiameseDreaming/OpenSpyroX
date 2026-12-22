from pathlib import Path
s=Path('host-build/guest_perspective.c').read_text()
for i,name in enumerate(('RenderWorldChunks','EmitActorDrawList','RasterizeSpyroModel','DrawPortalsAndSky','DrawOTag')):
    a=s.index('\nvoid w2c_spyro_'+name+'(')
    b=s.index('\n}',a)
    body=s[a:b]
    assert body.count('FUNC_PROLOGUE;')==body.count('FUNC_EPILOGUE;')==1 and 'return' not in body and 'VSync' not in body,name
    body=body.replace('FUNC_PROLOGUE;',f'''FUNC_PROLOGUE;
  uint64_t start106=x_gte_profile?xbox_timing_read_tsc():0;''').replace('FUNC_EPILOGUE;',f'''if(start106){{
    x_raster_live.cycles[{i}]+=(uint32_t)(xbox_timing_read_tsc()-start106);
    ++x_raster_live.calls[{i}];
  }}
  FUNC_EPILOGUE;''')
    s=s[:a]+body+s[b:]
s='#include "raster_profile.h"\n'+s
out=Path('host-build/guest_timing.c')
if not out.exists(): out.write_text(s)
elif s!=out.read_text(): raise SystemExit('Unexpected private guest')
