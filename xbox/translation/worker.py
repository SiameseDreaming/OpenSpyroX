"""Keep the translated gameplay HUD in sync with the corrected menu quad."""
from pathlib import Path
src=Path('host-build/translated.c').read_text()
start=src.index('  var_B9:;',src.index('void w2c_spyro_EnqueueHudSprites(w2c_spyro* instance) {'))
end=src.index('  var_B11:;',start)
hud=src[start:end]
assert 'var_i2 = 1385u;' in hud and 'g_abHudEggIconBlock' in hud
for offset in (29,37):
    i=hud.index(f'var_i1 = {offset}u;')
    j=hud.index('    i32_store8_default32',i)
    assert hud[i:j].endswith('    var_i1 += var_i2;\n')
    hud=hud[:j]+'    var_i1 -= (var_i1-var_i2 > 1u);\n'+hud[j:]
Path('host-build/game_worker.c').write_text(src[:start]+hud+src[end:])
