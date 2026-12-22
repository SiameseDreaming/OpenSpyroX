"""Set a stable homebrew identity after cxbe, without touching other builds."""
from pathlib import Path
import struct
p=Path(__file__).resolve().parent/'bin/default.xbe'
b=bytearray(p.read_bytes())
def word(i):
    return struct.unpack_from('<I',b,i)[0]
assert b[:4]==b'XBEH'
cert=word(0x118)-word(0x104)
assert 0x178<=cert<=len(b)-0x5c and word(cert)>=0x5c
assert word(cert+8) in (0xffff0002,0x4f535059)
if word(cert+8)!=0x4f535059:
    struct.pack_into('<I',b,cert+8,0x4f535059)
    tmp=p.with_suffix('.tmp')
    tmp.write_bytes(b)
    tmp.replace(p)
