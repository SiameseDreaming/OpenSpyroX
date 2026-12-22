# Browser builder

Build the [release XBE](../README.md#build-from-source) first. Use the same
checkout, generated headers and pinned upstream for packaging. The template
generator strips the model, face geometry, blink offsets, texture atlas and XA
lane records and substitutes the lettering from letters.txt. Only the verified
US disc can restore those regions to the expected hashes.

From the repository root on Linux with Node 22, npm, Clang 21, LLD,
wasi-libc and libclang-rt-21-dev-wasm32 installed, run

```sh
npm ci --prefix web
bash web/build.sh
python3 -m http.server 8000 --bind 127.0.0.1 --directory build/site
```

Open http://127.0.0.1:8000/ in a regular Chrome or Edge window. Use a
writable disk with room for temporary files. The worker keeps the 662 MB
disc in WebAssembly memory and assembles seekable pack outputs in chunks.
Private browsing and limited memory or disk space can interrupt a build.

## Test and deploy

```sh
web/node_modules/.bin/playwright install chromium
node web/test.js /path/to/game.bin /path/to/game.cue build/browser.zip
python3 web/check.py build/browser.zip
```

Use a fresh output path and a temporary directory with ample space.
The Chromium test serves local assets through Playwright, checks invalid
inputs and saves the actual browser download. The Python check verifies
ZIP members, CRCs and SHA-256 values against the pack manifest and locally
generated reference XBE. Neither test runs the game.

Publish only index.html, app.js, worker.js, converter.wasm and licenses.txt
from build/site at the root of the gh-pages branch. Never publish build/web,
disc dumps, output ZIPs, game packs, test profiles or personal saves.
