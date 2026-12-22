#!/usr/bin/env bash
set -euo pipefail
if [[ $# == 1 ]]; then set -- "$(realpath "$1")"; fi
cd "$(dirname "$0")"
export NXDK_DIR="${NXDK_DIR:?Set NXDK_DIR to an absolute nxdk checkout}"
export PATH="$NXDK_DIR/bin:$PATH"
if [[ $# == 1 && -f "$1" ]]; then
    bash setup.sh "$1"
elif [[ $# != 0 || ! -s host-build/game_worker.obj ]]; then
    echo 'Usage: bash xbox/build.sh /absolute/path/to/SCUS-94228.cue' >&2
    exit 1
elif [[ ${REBUILD_WORKER:-0} == 1 ]]; then
    bash translation/compile.sh
fi
make -C game -j4 all
python3 tests/verify.py
