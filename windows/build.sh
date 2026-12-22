#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
cc=${WIN_CC:-x86_64-w64-mingw32-gcc}
up=${UPSTREAM:-build/upstream}
python3 windows/template.py "${1:-xbox/game/bin/default.xbe}" "$up"
x86_64-w64-mingw32-windres --preprocessor="$cc" --preprocessor-arg=-E --preprocessor-arg=-xc --preprocessor-arg=-DRC_INVOKED -Ibuild/windows -Iwindows windows/dialog.rc -O coff -o build/windows/dialog.obj
flags=(-std=gnu11 -O2 -fwrapv -fno-strict-aliasing -ffunction-sections -Ibuild/windows)
"$cc" "${flags[@]}" -I"$up/src/native/handasm" -c windows/rebuild.c -o build/windows/rebuild.obj
"$cc" "${flags[@]}" -Wall -Wextra -Werror -DBUILDER_PACK -DUNICODE -D_UNICODE -municode -mwindows \
    -static -s -Wl,--gc-sections -Wl,--no-insert-timestamp windows/builder.c xbox/assets/pack_convert.c \
    build/windows/{rebuild,dialog}.obj -lbcrypt -lcomdlg32 -lcomctl32 -lole32 -lshell32 -o build/windows/OpenSpyroX-Builder.exe
"$cc" -std=gnu11 -municode -DUNICODE -D_UNICODE -static -Wall -Wextra -Werror -O2 -s \
    windows/gui_test.c -o build/windows/gui_test.exe
mkdir -p build/dist
cp build/windows/OpenSpyroX-Builder.exe build/dist/
(cd build/dist && sha256sum OpenSpyroX-Builder.exe)
