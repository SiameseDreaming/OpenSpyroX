"""Generate Xbox sources from the pinned native build and a verified US disc."""
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

xbox = Path(__file__).resolve().parents[1]
build = xbox.parent / 'build'
upstream = build / 'upstream'
out = xbox / 'host-build'
sys.path.insert(0, str(xbox / 'assets'))
from core_pack import pack

if __name__ == '__main__':
    cue = Path(sys.argv[1]).absolute()
    assets = build / 'local-assets'
    if not assets.exists():
        pack(cue, assets)
    subprocess.run(["sha256sum", "-c", xbox/"tests/packs.sha256"], cwd=assets, check=True)
    subprocess.run([sys.executable, xbox/'assets/index.py'], check=True)
    with tempfile.TemporaryDirectory(dir=build) as work:
        generator = shutil.copytree(xbox/'codegen', Path(work)/'generator')
        subprocess.run(['bash', 'generate.sh', upstream, out], cwd=generator, check=True)
        subprocess.run(['bash', xbox/'assets/generate.sh', upstream, cue, out], cwd=work, check=True)
