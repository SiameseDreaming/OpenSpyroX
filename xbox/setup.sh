#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
rev=$(cat xbox/upstream/source_commit.txt)
up=build/upstream
export UV_CACHE_DIR="${UV_CACHE_DIR:-$PWD/build/uv}"
export XBOX_ASSETS="$PWD/build/local-assets"
unset PYTHONOPTIMIZE
python3 xbox/assets/core_pack.py --check "$1"
"${ASSET_PYTHON:-python3}" -c 'import cv2, numpy'
if [[ ! -e "$up/.git" ]]; then
    git init -q "$up"
    git -C "$up" remote add origin https://github.com/theMagicalKarp/open-spyro.git
fi
if ! git -C "$up" rev-parse --verify -q HEAD >/dev/null; then
    git -C "$up" fetch --depth=1 origin "$rev"
    git -C "$up" checkout --detach "$rev"
fi
(
    cd "$up"
    [[ $(git rev-parse HEAD) == "$rev" ]] || { echo "Expected upstream $rev" >&2; exit 1; }
    for sub in external/{psyz,tomlc17,imgui,implot}; do
        if [[ ! -e "$sub/.git" ]]; then git submodule update --init "$sub"; fi
        [[ $(git -C "$sub" rev-parse HEAD) == "$(git rev-parse "HEAD:$sub")" ]] || exit 1
    done
    git diff --exit-code HEAD --ignore-submodules=untracked
    bash tools/native_setup.sh check || bash tools/native_setup.sh
    cmake -G "Unix Makefiles" -S native -B build/native -DCMAKE_BUILD_TYPE=Release
    cmake --build build/native --target wasm_modules-configure
    # __FILE__ strings occupy guest memory. Keep offsets independent of checkout location.
    cmake -S native/wasm -B build/native/wasm "-DCMAKE_C_FLAGS=-ffile-prefix-map=$PWD=/openspyrox/upstream/open-spyro-source"
    cmake --build build/native --target spyro --parallel 6
)
sha256sum -c xbox/tests/upstream.sha256
python3 xbox/tests/prepare.py "$1"
(cd xbox && bash translation/compile.sh)
sha256sum -c xbox/tests/inputs.sha256
