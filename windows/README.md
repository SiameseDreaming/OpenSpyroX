# Windows builder development

Follow the [source build](../README.md#build-from-source) first. Use the same
checkout and generated headers for the XBE and the builder. On Linux install
the x86-64 MinGW-w64 GCC and binutils packages, including windres.

```bash
bash windows/build.sh
```

If the compiler has a different name, set `WIN_CC`, for example
`WIN_CC=x86_64-w64-mingw32-gcc-posix bash windows/build.sh`.
The standalone application is `build/dist/OpenSpyroX-Builder.exe`. Keep
**everything in `build/windows/` local**, including the reference executable,
temporary template, generated code and test harness. Never publish a disc dump,
converted packs, local profiles or test outputs.

## What the builder does

- Packaging checks the XBE, maps local SDK diagnostic paths and removes the
  model, face geometry, blink offsets, texture atlas and XA lane records.
  The template keeps executable code, project animation controls, lighting,
  offsets and verification metadata. The reflected alphabet is drawn from
  `letters.txt` instead of the captured game font.
- At runtime the application checks the CUE and SHA-256 of the opened BIN
  before reading any fixed offsets. It shares the Linux pack converter and
  the original guest pose routine. The model and textures are read directly
  from the supported US disc. Alignment uses a quaternion fit to reproduce
  the source build's pose deltas without a Python runtime.
- All four files must match their expected hashes before the temporary
  folder is renamed to OpenSpyroX. Failed conversions clean up their own
  staging files. A power loss can leave a partial `OpenSpyroX-*.tmp` folder.
  Keep the original BIN and CUE separate from the generated installation.

## Developer validation

Run from the repo root with Python 3.10+ on Windows, or under WSL with
Windows interop enabled. Use a Windows temp folder with at least 4 GB free.
The test copies the BIN, corrupts only the temporary copy, restores it, starts
a hidden instance of the real dialog, clicks Build game and checks output
hashes and overwrite protection.

```powershell
python windows/test.py "D:\Dumps\Spyro the Dragon (USA).bin"
```

```bash
python3 windows/test.py "/path/to/game.bin" --temp /mnt/c/WindowsTempFolder
```

For unattended use the application accepts
`--build "path.cue" "path.bin" "existing parent folder"`. Exit code 0 means
success. Codes 1–3 indicate a CUE, path mismatch or disc validation problem.
Codes 4–6 cover destination, existing installation and free space. Codes 7–10
cover I/O, verification, finalization and usage or startup errors.

Before release, test the generated installation on a physical Xbox. Check
normal startup, audio, save compatibility and the optional cinematic. The
Windows file checks cannot establish those results. Check source and binary
redistribution terms for all dependencies separately.
