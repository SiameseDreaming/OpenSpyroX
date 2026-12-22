"""Windows/WSL integration test. Use a private temp directory on a Windows drive."""
import argparse
from pathlib import Path
import hashlib
import os
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
products = root / 'build/windows'


def win(path):
    if os.name == 'nt':
        return str(path.absolute())
    return subprocess.check_output(['wslpath', '-w', str(path.absolute())], text=True).strip()


def verify(d, source):
    exe = d/'OpenSpyroX-Builder.exe'
    gui = d/'gui_test.exe'
    for tool in (exe, gui):
        shutil.copyfile(products/tool.name, tool)
    cue = d/'Test sheet.cue'
    image = d/'My Disc.bin'
    folder = d/'OpenSpyroX'

    def expect(code, selected=image):
        cmd = [exe, '--build', win(cue), win(selected), win(d)]
        ret = subprocess.run(cmd, cwd=d, timeout=240).returncode
        if ret != code:
            raise RuntimeError(f'Expected status {code}, got {ret}')
        print('PASS exit', code, flush=True)

    cue.write_bytes(b'not a cue')
    expect(1)
    cue.write_bytes(b'FILE "My Disc.bin" BINARY\r\n TRACK 01 MODE2/2352\r\n INDEX 01 00:00:00\r\n')
    expect(2, cue)
    image.write_bytes(b'truncated')
    expect(3)
    shutil.copyfile(source, image)
    with image.open('r+b') as fp:
        orig = fp.read(1)
        fp.seek(0)
        fp.write(bytes([orig[0] ^ 1]))
    expect(3)
    if folder.exists():
        raise RuntimeError('Invalid input created an installation')
    with image.open('r+b') as fp:
        fp.write(orig)
    subprocess.run([gui, win(exe), win(cue), win(image), win(d)], cwd=d, check=True, timeout=200)
    expect(5)
    hashes = {}
    for line in (root/'xbox/tests/packs.sha256').read_text().splitlines():
        digest, name = line.split()
        if name != 'Wad.json':
            hashes[name] = digest
    hashes['default.xbe'] = hashlib.sha256((products/'reference.xbe').read_bytes()).hexdigest()
    if sorted(p.name for p in folder.iterdir()) != sorted(hashes):
        raise RuntimeError('Unexpected file list')
    for name, expected in hashes.items():
        digest = hashlib.sha256()
        with (folder/name).open('rb') as fp:
            for chunk in iter(lambda: fp.read(1 << 20), b''):
                digest.update(chunk)
        if digest.hexdigest() != expected:
            raise RuntimeError(f'Incorrect output {name}')
        print('PASS', name, flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('bin', type=Path)
    parser.add_argument('--temp', type=Path, required=os.name != 'nt')
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='OpenSpyroX-test-', dir=args.temp) as work:
        verify(Path(work).absolute(), args.bin)
