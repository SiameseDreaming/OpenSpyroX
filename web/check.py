"""Independently verify the downloaded ZIP against local reference outputs."""
import hashlib
from pathlib import Path
import sys
import zipfile

expected = {name: digest for digest, name in
            (row.split() for row in Path('xbox/tests/packs.sha256').read_text().splitlines())
            if not name.endswith('.json')}
expected['default.xbe'] = hashlib.sha256(Path('build/web/reference.xbe').read_bytes()).hexdigest()
with zipfile.ZipFile(sys.argv[1]) as archive:
    assert sorted(archive.namelist()) == sorted('OpenSpyroX/' + name for name in expected)
    for name, digest in expected.items():
        with archive.open('OpenSpyroX/' + name) as stream:
            sha = hashlib.sha256()
            for block in iter(lambda: stream.read(1048576), b''):
                sha.update(block)
            assert sha.hexdigest() == digest, name
            print(name, 'OK')
