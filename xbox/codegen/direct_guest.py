"""Derive a private guest, keeping the generated operations and conversions."""
from pathlib import Path

root = Path(__file__).resolve().parent/'host-build'
source = (root/'guest_scalar.c').read_text()
start = source.index('#include "math_scalar.h"')
end = source.index('#if defined(_MSC_VER)',start)
block = source[start:end]
# Share typed bodies instead of copying the full resolver into 150k sites.
for before, after, expected in (
    ('#include "math_scalar.h"', '#include "direct_direct.h"', 1),
    ('xbox_math_scalar_checked(addr, sizeof(t1))','xbox_direct_scalar_checked(addr, sizeof(t1))',2),
    ('static inline t3 name##_unchecked','static __attribute__((noinline)) t3 name##_unchecked',1),
    ('static inline void name##_unchecked','static __attribute__((noinline)) void name##_unchecked',1)):
    if block.count(before)!=expected:
        raise SystemExit(f'Unexpected Xbox scalar template: {before}')
    block=block.replace(before,after)
for name,data in [('guest_direct.c',source[:start]+block+source[end:]),
                  ('direct_helpers.inc',block)]:
    p=root/name
    if p.is_symlink() or (p.exists() and p.read_text()!=data):
        raise SystemExit(f'Refusing to replace edited {p}')
    if not p.exists():
        p.write_text(data)
