"""Capture model RAM, native VRAM and alphabet from the pinned headless host."""
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

root = Path(sys.argv[1]).resolve()
disc = Path(sys.argv[2]).resolve()
native = root/'build/native'
main = root/'src/native/host/main.c'
src = main.read_text()
hook = '  frames_run++;'
if src.count(hook)!=1:
    raise ValueError('Unexpected upstream frame hook')
src = src.replace(hook, hook + r'''
  if (frames_run == 490) {
    write_ram_dump("model.bin");
    capture_vram();
    char *label = psx_ptr(&env.memory, PSX_RAM_BASE+68460);
    if (memcmp(label,"CONTINUE",8)) abort();
    memcpy(label, "ABCDEFGH",8);
    memcpy(label+12, "IJKLMNOPQ",9);
    memcpy(label+36, "RSTUVWXYZ",9);
  }''')
decl = 'int Draw_ExequeSync(void);'
src = src.replace('int native_frame_hook(void) {', 'static void capture_vram(void);\nint native_frame_hook(void) {')
src = src.replace(decl,decl+r'''
static void capture_vram(void) {
    unsigned short pixels[512 * 1024];
    VramRect rect = {0,0,1024,512};
    Draw_StoreImage(&rect, (unsigned long *)pixels);
    Draw_ExequeSync();
    FILE *file = fopen("vram.bin", "wb");
    if (!file || fwrite(pixels,sizeof pixels,1,file)!=1 || fclose(file)) abort();
}''')
out = Path.cwd()
file = out/'capture.c'
file.write_text(src)
cmd = next(shlex.split(e['command']) for e in json.loads((native/'compile_commands.json').read_text())
           if e['file']==str(main))
obj = cmd[cmd.index('-o')+1]
subprocess.run(cmd[:cmd.index('-o')]+['-I'+str(main.parent),'-c',file,'-o',out/'capture.o'],check=True,cwd=native)
link = shlex.split((native/'CMakeFiles/spyro.dir/link.txt').read_text())
link[link.index(obj)] = out/'capture.o'
link[link.index('-o')+1] = out/'capture'
subprocess.run([s for s in link if not str(s).startswith('-Wl,--dependency-file')],check=True,cwd=native)
with tempfile.TemporaryDirectory() as home:
    env = dict(os.environ, HOME=home, XDG_CONFIG_HOME=home, XDG_DATA_HOME=home,
               SDL_VIDEODRIVER='offscreen', SDL_AUDIODRIVER='dummy')
    subprocess.run([out/'capture','--disc',disc,'--headless','--no-config','--fast',
                    '--deterministic','--frames','600','--set','debug.start.level=10',
                    '--set','debug.start.direct=true','--press','500:start:5',
                    '--memcard','none','--memcard2','none','--screenshot',out/'font.bmp'],
                   check=True,env=env,timeout=120)
