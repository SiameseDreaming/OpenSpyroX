#!/usr/bin/env bash
# Run from an isolated copy of these transformations. Keep all stages local.
set -euo pipefail
src="$1"
out="$2"
mkdir -p host-build/{base,fast} "$out"
python3 memory_rewrite.py "$src/build/native/spyro_w.c" host-build/guest_memory.c --audit host-build/audit.txt
for step in scalar_guest direct_guest gte_guest perspective_guest timing_guest world_guest \
            native_guest precision_portals vectors/build generate_base generate_fast renderer/worker travel/worker; do
    python3 "$step.py"
done
cat host-build/travel_worker.c damage.inc >host-build/combat_worker.c
python3 input_hook.py
python3 menus.py
cat host-build/menu_worker.c serializer.inc | sed \
    -e 's@../upstream/open-spyro/include/pad_buttons.h@../include/pad_buttons.h@g' \
    -e 's@host-build/fast/@projection/@g' -e 's/run216_/run_live_/g' >"$out/translated.c"
python3 native_spu.py "$src/external/psyz"
python3 mix/build.py
python3 sound/mixer.py
cp host-build/{geometry,spu}.inc "$out"
