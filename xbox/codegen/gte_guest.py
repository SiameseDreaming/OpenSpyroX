from pathlib import Path
src=Path('host-build/guest_direct.c').read_text()
out=Path('host-build/guest_gte.c')
for group,names in enumerate(('RTPS Psyz_GteRtps','RTPT Psyz_GteRtpt','MVMVA','NCLIP_cmd')):
    for name in names.split():
        start=src.index('\nvoid w2c_spyro_'+name+'(')
        end=src.index('\n}',start)
        body=src[start:end]
        assert body.count('FUNC_PROLOGUE;')==body.count('FUNC_EPILOGUE;')==1 and 'return' not in body,name
        src=src[:start]+body.replace('FUNC_PROLOGUE;',f'FUNC_PROLOGUE;\n  uint64_t begin104=x_gte_enter({group});').replace('FUNC_EPILOGUE;',f'x_gte_leave({group},begin104);\n  FUNC_EPILOGUE;')+src[end:]
src='#include "gte_gte.h"\n'+src
if not out.exists(): out.write_text(src)
elif out.read_text()!=src: raise SystemExit('Unexpected private guest source')
