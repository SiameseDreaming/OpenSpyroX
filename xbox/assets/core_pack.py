"""Build a new local, disc-specific installation without changing its inputs."""
import hashlib
import json
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile

def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda:f.read(1<<20),b''):
            h.update(chunk)
    return h.hexdigest()

def disc_image(cue):
    match=re.fullmatch(r'\s*FILE\s+"([^"\\/]+)"\s+BINARY\s+TRACK\s+01\s+MODE2/2352\s+INDEX\s+01\s+00:00:00\s*',cue.read_text(),re.I)
    if not match:
        raise ValueError('Expected a single MODE2/2352 track in the CUE directory')
    image=cue.parent/match[1]
    if digest(image)!='fc866b2a02e010a6658f8af2de28bb3001eb33513e5924af014e35643c6dee37':
        raise ValueError('Unsupported disc image. Expected the verified SCUS-94228 USA dump.')
    return image

def pack(cue,out):
    image=disc_image(cue)
    src=Path(__file__).resolve().parent
    if out.exists():
        raise FileExistsError(out)
    out.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out.parent) as tmp:
        exe=Path(tmp)/'convert'
        target=Path(tmp)/'install'
        target.mkdir()
        data=target/'Data.pak'
        music=target/'Audio.pak'
        subprocess.run(['cc','-O3','-std=gnu11','-Wall','-Wextra','-Werror','-fwrapv',src/'pack_convert.c','-o',exe],check=True)
        subprocess.run([exe,image,data,music],check=True)
        with data.open('rb') as f:
            f.seek(2048)
            toc=list(struct.iter_unpack('<II',f.read(2048)))
        slots={}
        cursor=2048
        for i,(offset,size) in enumerate(toc):
            if not size and not offset:
                continue
            if offset!=cursor or size%2048:
                raise ValueError('Unexpected WAD layout')
            slots[i]=dict(first_sector=37+offset//2048,bytes=size)
            cursor+=size
        if cursor!=110260224:
            raise ValueError('Incomplete WAD')
        (target/'Wad.json').write_text(json.dumps(slots,indent=2)+'\n')
        (target/'SCUS-94228.cue').write_bytes(b'FILE "Data.pak" BINARY\r\n  TRACK 01 MODE2/2352\r\n    INDEX 01 00:00:00\r\n')
        files=sorted(target.iterdir())
        (target/'Assets.sha256').write_text(''.join(f'{digest(p)}  {p.name}\n' for p in files))
        target.rename(out)
        print('WAD slots',len(slots),'installation',out)

if __name__=='__main__':
    if len(sys.argv)==3 and sys.argv[1]=='--check':
        disc_image(Path(sys.argv[2]))
        sys.exit(0)
    if len(sys.argv)!=3:
        sys.exit('Usage: python3 core_pack.py input.cue new-directory')
    pack(Path(sys.argv[1]),Path(sys.argv[2]))
