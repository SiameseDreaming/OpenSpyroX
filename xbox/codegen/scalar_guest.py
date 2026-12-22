"""Change only the generated scalar load/store helpers in a private copy."""
from pathlib import Path
import re

root = Path(__file__).resolve().parent / 'host-build'
source = (root/'guest_memory.c').read_text()
start = source.index('#define DEF_MEM_CHECKS0(')
end = source.index('DEFINE_LOAD(i32_load,', start)
block = source[start:end]
# DEF_MEM_CHECKS2 and the macros for bulk operations stay intact.
split = block.index('#define DEF_MEM_CHECKS2(')
prefix, tail = block[:split], block[split:]
prefix, count = re.subn(r'^    MEMCHECK_(?:GENERAL|DEFAULT32)\(mem, (?:wasm_rt_local_memory_size, )?addr, mem_type\); +\\\n', '', prefix, flags=re.M)
if count != 4 or prefix.count('name##_unchecked(') != 4:
    raise SystemExit('Unexpected scalar prechecks')
old = 'MEM_ADDR_MEMOP(mem, addr, sizeof(t1))'
if tail.count(old) != 2 or source.count('DEF_MEM_CHECKS0(')!=2 or source.count('DEF_MEM_CHECKS1(')!=2:
    raise SystemExit('Unexpected scalar mapping')
block = '#include "math_scalar.h"\n' + prefix + tail.replace(old, 'xbox_math_scalar_checked(addr, sizeof(t1))')
out = source[:start] + block + source[end:]
for name, data in [('guest_scalar.c',out),('scalar_helpers.inc',block+source[end:source.index('#if defined(_MSC_VER)',end)])]:
    dest = root/name
    if dest.is_symlink() or (dest.exists() and dest.read_text()!=data):
        raise SystemExit(f'Refusing to overwrite {dest}')
    if not dest.exists():
        dest.write_text(data)
