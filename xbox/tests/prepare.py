"""Import only the pinned private build inputs into an extracted source tree."""
import hashlib
from pathlib import Path
import shutil
import sys

def prepare(source, dest):
    copies = []
    for line in Path(__file__).with_name('inputs.sha256').read_text().splitlines():
        digest, name = line.split()
        src, dst = source/name, dest/name
        for f in (src, dst) if dst.exists() else (src,):
            if not f.is_file() or hashlib.sha256(f.read_bytes()).hexdigest() != digest:
                raise ValueError(f'Missing or different input {f}')
        if not dst.exists():
            copies.append((src,dst))
    for src,dst in copies:
        dst.parent.mkdir(exist_ok=True, parents=True)
        shutil.copyfile(src,dst)
    print(f'Checked prepared inputs, imported {len(copies)} files')

if __name__ == '__main__':
    if len(sys.argv)!=2:
        sys.exit('Usage: python3 xbox/tests/prepare.py /path/to/prepared/project')
    prepare(Path(sys.argv[1]).resolve(),Path(__file__).resolve().parents[2])
