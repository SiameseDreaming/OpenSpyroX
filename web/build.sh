#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
up=${UPSTREAM:-build/upstream}
python3 web/template.py "${1:-xbox/game/bin/default.xbe}" "$up"
python3 web/template.py "${2:-xbox/host-build/xemu/default.xbe}" "$up" --xemu
dest=build/site
mkdir -p "$dest"
sdk=${WASI_SYSROOT:-/usr}
version=$(clang -dumpversion | cut -d. -f1)
compile_converter() {
local layout=$1 output=$2
shift 2
clang "$@" -std=gnu23 --target=wasm32-wasi --sysroot="$sdk" -mexec-model=reactor -O3 -fwrapv \
  -fno-strict-aliasing -DBUILDER_PACK -I"$layout" -Ixbox/assets \
  -I"$up/src/native/handasm" web/bridge.c web/rebuild.c xbox/assets/pack_convert.c \
  -nodefaultlibs -lc -lm "$sdk/lib/llvm-$version/lib/clang/$version/lib/wasi/libclang_rt.builtins-wasm32.a" \
  -Wl,--strip-all -o "$dest/$output"
}
compile_converter build/web converter.wasm
compile_converter build/web-xemu xemu.wasm -DOPENSPYROX_XEMU
python3 - <<'PY'
import json, pathlib, re
header = pathlib.Path('build/web/layout.h').read_text()
hashes = dict(re.findall(r'#define HASH_(\w+) "([0-9a-f]{64})"', header))
assert set(hashes) == {'Audio','Data','Cue','XBE'}
other = pathlib.Path('build/web-xemu/layout.h').read_text()
hashes['xemu'] = re.search(r'#define HASH_XBE "([0-9a-f]{64})"', other)[1]
if hashes['xemu'] == hashes['XBE']:
    raise SystemExit('Identical Xbox and xemu executables')
pathlib.Path('build/web/hashes.json').write_text(json.dumps(hashes))
PY
web/node_modules/.bin/esbuild web/worker.js --bundle --outfile="$dest/worker.js"
cat web/node_modules/{fflate,@noble/hashes}/LICENSE > "$dest/licenses.txt"
cp web/index.html web/app.js "$dest/"
