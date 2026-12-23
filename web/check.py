"""Independently validate a downloaded ZIP or XISO and hash every file."""
import hashlib
from pathlib import Path
import struct
import sys
import zipfile

path = Path(sys.argv[1])
expected = {name: digest for digest, name in
            (row.split() for row in Path('xbox/tests/packs.sha256').read_text().splitlines())
            if not name.endswith('.json')}
folder = 'web-xemu' if path.suffix == '.iso' else 'web'
expected['default.xbe'] = hashlib.sha256((Path('build') / folder / 'reference.xbe').read_bytes()).hexdigest()


def check(name, stream, size):
    sha = hashlib.sha256()
    while size:
        block = stream.read(min(size, 1048576))
        assert block, 'Truncated ' + name
        sha.update(block)
        size -= len(block)
    assert sha.hexdigest() == expected.pop(name), name
    print(name, 'OK')


def check_disc(stream):
    sector = 2048
    size = path.stat().st_size
    assert size % (sector * 32) == 0
    stream.seek(32 * sector)
    header = stream.read(sector)
    assert header[:20] == header[-20:] == b'MICROSOFT*XBOX*MEDIA'
    root, length = struct.unpack_from('<II', header, 20)
    assert 32 < root < size // sector and 0 < length <= sector
    stream.seek(root * sector)
    table = stream.read(length)
    for name in list(expected):
        offset = 0
        seen = set()
        while True:
            assert offset not in seen, 'Directory loop'
            seen.add(offset)
            left, right, start, count, attr, n = struct.unpack_from('<HHIIBB', table, offset)
            entry = table[offset + 14:offset + 14 + n].decode('ascii')
            assert attr == 0x20 and len(entry) == n
            if entry == name:
                assert start > root and start * sector + count <= size
                stream.seek(start * sector)
                check(name, stream, count)
                break
            offset = 4 * (left if name.upper() < entry.upper() else right)
            assert offset, name


if path.suffix == '.iso':
    with path.open('rb') as stream:
        check_disc(stream)
else:
    with zipfile.ZipFile(path) as archive:
        assert sorted(archive.namelist()) == sorted('OpenSpyroX/' + name for name in expected)
        for name in list(expected):
            entry = archive.getinfo('OpenSpyroX/' + name)
            with archive.open(entry) as stream:
                check(name, stream, entry.file_size)
assert not expected
