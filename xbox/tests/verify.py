from pathlib import Path
import sys
sys.path.insert(0,'input')
from verify_build import check_image,check_map,require
root=Path('game')
image=(root/'bin/default.xbe').read_bytes()
symbols=(root/'openspyro.map').read_text()
check_image(image)
check_map(symbols)
for marker in ['_drawFilm_film','_openFilm_film','_closeFilm_film','_audioConnected_audio','_restored_qa']:
    require(marker in symbols,marker)
for text in [b'INSERT THE OK COMPUTER CD',b'TRAY OPEN',b'TRAY CLOSED',b'READING DISC',b'\\Device\\Cdrom0']:
    require(text in image,str(text))
require(b'Surprise.pcm' not in image and 'pcm.inc' not in (root/'main.c.d').read_text(),'file soundtrack dependency')
require(not list((root/'bin').glob('*.pcm')),'loose PCM')
print('PASS CD-only XBE, save identity, campaign worker, film, tray messages, no PCM dependency')
