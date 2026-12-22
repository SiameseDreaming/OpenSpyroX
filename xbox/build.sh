#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
export NXDK_DIR="${NXDK_DIR:-$PWD/../../nxdk}"
export PATH="$NXDK_DIR/bin:$PATH"
if [[ ! -s host-build/game_worker.obj || ${REBUILD_WORKER:-0} == 1 ]]; then
    python3 translation/worker.py
    nxdk-cc -DX_live_SUBPIXEL -O2 -fno-strict-aliasing -g0 -DWASM_RT_MEMCHECK_BOUNDS_CHECK=1 -DWASM_RT_USE_MMAP=0 -DWASM_RT_USE_SEGUE=0 \
        -I"$PWD" -I../build/native -I../build/native-tools/wasm2c-runtime -c host-build/game_worker.c -o host-build/game_worker.obj.tmp
    mv host-build/game_worker.obj.tmp host-build/game_worker.obj
fi
make -C game -j4 all
python3 tests/verify.py
