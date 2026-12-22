#!/usr/bin/env bash
set -euo pipefail
# Invoke from xbox/ after generating the translated guest.
src=../build/upstream
native="$src/build/native"
runtime="$src/build/native-tools/wasm2c-runtime"
mkdir -p host-build ../build/native ../build/native-tools/wasm2c-runtime
cp "$native/spyro_w.h" ../build/native/
cp "$runtime"/{wasm-rt.h,wasm-rt-impl.h} ../build/native-tools/wasm2c-runtime/
for part in spyro_w_got data_image; do
    nxdk-cc -O1 -g0 -I"$native" -I"$runtime" -I"$src/src/native/host" -c "$native/$part.c" -o "host-build/$part.obj"
done
for part in wasm-rt-impl wasm-rt-mem-impl; do
    nxdk-cc -std=c99 -O1 -g0 -DWASM_RT_USE_MMAP=0 -DWASM_RT_MEMCHECK_BOUNDS_CHECK=1 \
        -DWASM_RT_INSTALL_SIGNAL_HANDLER=0 -DWASM_RT_USE_SEGUE=0 -I"$runtime" -I"$native" \
        -c "$runtime/$part.c" -o "host-build/platform_${part//-/_}.obj"
done
python3 translation/worker.py
nxdk-cc -DX_live_SUBPIXEL -O2 -fno-strict-aliasing -g0 -DWASM_RT_MEMCHECK_BOUNDS_CHECK=1 \
    -DWASM_RT_USE_MMAP=0 -DWASM_RT_USE_SEGUE=0 -I"$PWD" -I"$native" -I"$runtime" \
    -c host-build/game_worker.c -o host-build/game_worker.obj.tmp
mv host-build/game_worker.obj.tmp host-build/game_worker.obj
