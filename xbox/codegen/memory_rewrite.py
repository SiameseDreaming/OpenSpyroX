#!/usr/bin/env python3
"""Strict WABT wasm2c memory rewrite for stock-64MiB original Xbox.

Input: build/native/spyro_w.c (unmodified). Output: separate generated C.
Supports both legacy direct-data and newer MEM_ADDR WABT bulk helper forms.
Does NOT make the module safe to instantiate/run: host ABIs, trap and memory
lifetime, function tables, overlays and I/O still need implementation.
"""
import argparse
from pathlib import Path
import re

parser = argparse.ArgumentParser()
parser.add_argument('src', type=Path)
parser.add_argument('dst', type=Path)
parser.add_argument('--audit', required=True, type=Path)
args = parser.parse_args()

src = args.src.read_text()
if 'XBOX04_PATCHED_WASM2C' in src:
    raise SystemExit('Already patched. Use the original build/native/spyro_w.c.')
for name in ('MEM_ADDR_MEMOP', 'MEMCHECK_DEFAULT32', 'MEMCHECK_GENERAL',
             'RANGE_CHECK', 'LOAD_DATA'):
    if not re.search(r'^#define\s+' + name + r'\s*\(', src, re.M):
        raise SystemExit(f'Unexpected WABT template: missing {name}; no file written')

anchor = '// When using guard pages, reads have to be immediately consumed'
if src.count(anchor) != 1:
    raise SystemExit('Cannot locate unique WABT macro insertion point; no file written')

# In this wasm2c family, MEM_ADDR_MEMOP is a 3-argument macro.  The previous
# fix mistakenly introduced a 2-argument override. Refuse unexpected arities.
arity_set = set()
for hit in re.finditer(r'^#define\s+MEM_ADDR_MEMOP\s*\(([^)]*)\)', src, re.M):
    arity_set.add(len([x for x in hit.group(1).split(',') if x.strip()]))
if arity_set != {3}:
    raise SystemExit(f'Unexpected MEM_ADDR_MEMOP arity: {sorted(arity_set)}; no file written')

# Do NOT redefine RANGE_CHECK: that macro is also used by function-table
# operations. Redirect the byte-addressing macros and ordinary memory checks.
patch = '''/* XBOX04_PATCHED_WASM2C: checked mapping to compact Xbox memory.
   Memory pointers are guest offsets, not Xbox host addresses. */
#include "memory_memory_adapter.h"
#undef MEM_ADDR
#define MEM_ADDR(mem, addr, n) \\
  xbox_memory_guest_checked((uint64_t)(addr), (uint64_t)(n))
#undef MEM_ADDR_MEMOP
#define MEM_ADDR_MEMOP(mem, addr, n) \\
  xbox_memory_guest_checked((uint64_t)(addr), (uint64_t)(n))
#undef MEMCHECK_DEFAULT32
#define MEMCHECK_DEFAULT32(mem, local_memory_size, a, t) \\
  do { if (!xbox_memory_guest_valid((uint64_t)(a), (uint64_t)sizeof(t))) TRAP(OOB); } while (0)
#undef MEMCHECK_GENERAL
#define MEMCHECK_GENERAL(mem, a, t) \\
  do { if (!xbox_memory_guest_valid((uint64_t)(a), (uint64_t)sizeof(t))) TRAP(OOB); } while (0)
'''
s = src.replace(anchor, patch + '\n' + anchor)

# LOAD_DATA is a macro with a continuation body. Rewrite the entire macro,
# not only the old data-index expression: its old RANGE_CHECK uses the PC
# virtual memory size and would reject valid PSX high-address aliases on Xbox.
load_pattern = re.compile(
    r'^#define\s+LOAD_DATA\s*\(m,\s*o,\s*i,\s*s\)\s*\\\s*\n'
    r'(?P<body>.*?^\s*\}\s*while\s*\(0\)\s*$)', re.M | re.S)
found = list(load_pattern.finditer(s))
if len(found) != 1:
    raise SystemExit(f'Unexpected LOAD_DATA body count={len(found)}; no output written')
body = found[0].group('body')
old_bulk = bool(re.search(r'load_data\s*\(\s*&\s*\(m\)\.data\s*\[o\]', body))
new_bulk = bool(re.search(r'load_data\s*\(\s*MEM_ADDR\s*\(\s*&m\s*,', body))
if (old_bulk + new_bulk) != 1 or 'RANGE_CHECK' not in body:
    raise SystemExit('Unknown LOAD_DATA implementation; refusing unsafe rewrite')
replacement = '''#define LOAD_DATA(m, o, i, s) \\
  do { \\
    load_data(xbox_memory_guest_checked((uint64_t)(o), (uint64_t)(s)), (i), (s)); \\
  } while (0)'''
s = s[:found[0].start()] + replacement + s[found[0].end():]

# Bulk memory helpers have a single flat C function body in supported WABT
# templates. Rewrite only those helpers. A global RANGE_CHECK override would
# break independently-allocated tables, which require their own size checks.
styles = {}
for func, expected_check, op_pattern, new_op in [
    ('memory_fill', 'RANGE_CHECK(mem, d, n);',
     r'memset\s*\(\s*(?:&mem->data\[d\]|MEM_ADDR\(mem,\s*d,\s*n\))\s*,\s*val\s*,\s*n\s*\)',
     'memset(xbox_memory_guest_checked((uint64_t)d, (uint64_t)n), val, n)'),
    ('memory_copy', 'RANGE_CHECK(dest, dest_addr, n);',
     r'memmove\s*\(\s*(?:&dest->data\[dest_addr\]|MEM_ADDR\(dest,\s*dest_addr,\s*n\))\s*,\s*'
     r'(?:&src->data\[src_addr\]|MEM_ADDR\(src,\s*src_addr,\s*n\))\s*,\s*n\s*\)',
     'memmove(xbox_memory_guest_checked((uint64_t)dest_addr, (uint64_t)n), '
     'xbox_memory_guest_checked((uint64_t)src_addr, (uint64_t)n), n)'),
]:
    head = re.compile(r'\bstatic\s+inline\s+void\s+' + func + r'\s*\([^)]*\)\s*\{', re.S)
    matches = list(head.finditer(s))
    if len(matches) != 1:
        raise SystemExit(f'Unexpected {func} definition count={len(matches)}; no output written')
    start = matches[0].start()
    closing = s.find('\n}', matches[0].end())
    if closing < 0:
        raise SystemExit(f'Could not find {func} end; no output written')
    end = closing + 2
    chunk = s[start:end]
    if expected_check not in chunk:
        raise SystemExit(f'Unexpected {func} bounds-check pattern; no output written')
    if func == 'memory_copy' and 'RANGE_CHECK(src, src_addr, n);' not in chunk:
        raise SystemExit('Missing source bounds check in memory_copy; no output written')
    new_chunk, changed = re.subn(op_pattern, new_op, chunk)
    if changed != 1:
        raise SystemExit(f'Unexpected {func} pointer expression count={changed}; no output written')
    new_chunk = new_chunk.replace(expected_check, '/* Xbox guest pointer validates destination + length. */')
    if func == 'memory_copy':
        new_chunk = new_chunk.replace('RANGE_CHECK(src, src_addr, n);',
                                      '/* Xbox guest pointer validates source + length. */')
    s = s[:start] + new_chunk + s[end:]
    styles[func] = 'MEM_ADDR' if 'MEM_ADDR(' in chunk else 'legacy direct-index'

# The known WABT memory helper area ends at the funcref table definitions.
# Function-table indexing after this point is legitimate and must remain.
prelude_end = s.find('typedef enum {', s.find('static inline void memory_copy'))
if prelude_end < 0:
    prelude_end = s.find('typedef enum\n', s.find('static inline void memory_copy'))
if prelude_end < 0:
    raise SystemExit('Unknown helper/table boundary. No output written.')
prelude = s[:prelude_end]
unsafe = []
for ln, line in enumerate(prelude.splitlines(), 1):
    # WABT documents MEM_ADDR behaviour using literal mem->data[...] text.
    # Those full-line // comments are not executable guest-memory accesses.
    # Keep auditing every non-comment line, including code after comments.
    if line.lstrip().startswith('//'):
        continue
    if re.search(r'(?:(?:mem|dest|src)->data\s*\[|\(m\)\.data\s*\[)', line):
        if line.lstrip().startswith('#define MEM_ADDR_MEMOP'):
            continue  # inactive original template, redefined in patch
        unsafe.append((ln, line.strip()[:140]))

report = [
    f'Input: {args.src}',
    f'Output: {args.dst}',
    f'Input source bytes: {args.src.stat().st_size}',
    f'LOAD_DATA template: {"legacy direct-index" if old_bulk else "MEM_ADDR"}',
    'MEM_ADDR_MEMOP arity: 3',
    'Guest pointer macros: MEM_ADDR, MEM_ADDR_MEMOP',
    'Guest checks: MEMCHECK_DEFAULT32, MEMCHECK_GENERAL',
    'Memory-only bulk helpers patched; RANGE_CHECK preserved for function tables',
    f'memory_fill template: {styles["memory_fill"]}',
    f'memory_copy template: {styles["memory_copy"]}',
    f'Unreviewed direct guest-data indexing in helper prelude: {len(unsafe)}',
] + [f'  line {ln}: {content}' for ln, content in unsafe[:30]]
report.append(f'wasm_rt_grow_memory occurrences: {s.count("wasm_rt_grow_memory(")}')
args.audit.parent.mkdir(parents=True, exist_ok=True)
args.audit.write_text('\n'.join(report) + '\n')
if unsafe:
    raise SystemExit(f'ABORT: {len(unsafe)} unreviewed direct accesses; see {args.audit}. No output written.')
args.dst.parent.mkdir(parents=True, exist_ok=True)
args.dst.write_text(s)
print('PASS: supported wasm2c memory template safely rewritten')
print('Patched source:', args.dst)
print('Audit report:', args.audit)
