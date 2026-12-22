from pathlib import Path
p=Path('host-build')
s=(p/'guest_renderer_timed.c').read_text()
a='extern int bypass_world(unsigned); if(bypass_world(1))'
assert s.count(a)==1
s=s.replace(a,'extern int bypass_world(unsigned); extern int sky_travel(unsigned,unsigned); if(sky_travel(var_p1,0) || bypass_world(1))')
i=s.index('void w2c_spyro_EmitSkyMeshFogged(w2c_spyro* instance) {')
j=s.index('FUNC_PROLOGUE;',i)+len('FUNC_PROLOGUE;')
s=s[:j]+''' extern int sky_travel(unsigned,unsigned);
  if(sky_travel(0x80076de4u,1)){FUNC_EPILOGUE; return;}
'''+s[j:]
(p/'travel_worker.c').write_text(s+(Path('interactions/hooks.inc')).read_text())
