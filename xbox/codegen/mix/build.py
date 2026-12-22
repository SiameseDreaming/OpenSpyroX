from pathlib import Path
import os
os.chdir(Path(__file__).resolve().parents[1])
def write(p,s):
    if not p.exists() or p.read_text()!=s:p.write_text(s)
def edit(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
s=Path('host-build/native_spu.inc').read_text()
# Keep every signed fixed-point shift and sample in the original order.
# Unrolling makes the mirrored tap indices constants on the Xbox CPU.
for loop in ('for (int k = 0; k < 10; k++) {','for (int j = 0; j < 20; j++) {'):
    edit(loop,'#pragma GCC unroll 20\n    '+loop)
from mixer import optimize
write(Path('host-build/unrolled_spu.inc'),optimize(s))
