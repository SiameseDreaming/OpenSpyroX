# OpenSpyroX Alpha

OpenSpyroX brings *Spyro the Dragon* (1998) to the original Xbox. The game code comes from
[open-spyro by theMagicalKarp and contributors](https://github.com/theMagicalKarp/open-spyro).
This port adds native Xbox rendering, optional interpolated presentation,
widescreen support, controller rumble and Xbox profile saves.

**Alpha status** — Assisted testing covers all 35 levels. Unaided campaign
completion, extended stability and every gameplay interaction remain unverified.
Audio underruns and some level and balloon rendering fallbacks remain under
investigation. A successful build does not establish hardware performance.

[Build for original Xbox or xemu](https://siamesedreaming.github.io/OpenSpyroX/) · [Installation instructions](#browser-builder)

## Screenshots

Captured on an original Xbox in widescreen. Select an image to view it at full size.

<table>
  <tr>
    <td width="50%"><a href="docs/screenshots/title-screen.png"><img src="docs/screenshots/title-screen.png" alt="Spyro on the title screen with mountains behind him" width="100%"></a></td>
    <td width="50%"><a href="docs/screenshots/artisans-home.png"><img src="docs/screenshots/artisans-home.png" alt="Spyro and Sparx in the Artisans homeworld" width="100%"></a></td>
  </tr>
  <tr>
    <td><a href="docs/screenshots/dragon-treasure-room.png"><img src="docs/screenshots/dragon-treasure-room.png" alt="A crystallized dragon surrounded by gems and treasure chests" width="100%"></a></td>
    <td><a href="docs/screenshots/flight-over-the-viaduct.png"><img src="docs/screenshots/flight-over-the-viaduct.png" alt="Spyro flying towards a train crossing a viaduct" width="100%"></a></td>
  </tr>
  <tr>
    <td><a href="docs/screenshots/icy-platforms.png"><img src="docs/screenshots/icy-platforms.png" alt="Spyro facing a series of icy platforms under a starry sky" width="100%"></a></td>
    <td><a href="docs/screenshots/toasty-boss.png"><img src="docs/screenshots/shemp-boss.png" alt="Spyro facing Shemp and his scythe at sunset" width="100%"></a></td>
  </tr>
</table>

## Original Xbox controls

Launch `default.xbe` to play. **L3** and **R3**
mean pressing the left or right stick straight down until it clicks.

| Xbox input | Action |
| --- | --- |
| Left stick or D-pad | Move Spyro or navigate menus |
| A | Jump. Press again in the air to glide. Confirm menu selections. |
| B | Breathe fire |
| Hold X | Charge |
| Y | Hold while standing still to look around. Press while gliding to drop. |
| White / Black | Roll left / right |
| Left / right trigger | Rotate the camera left / right |
| Start | Start the game or open the pause menu |
| L3 | Open the inventory |
| R3 | Toggle frame interpolation during gameplay |

The left stick sends digital directions. The D-pad takes priority when both
are used. To skip the opening cinematic, press **A** or **Start**.

**Hold Start and Back together for 1.5 seconds to reboot the console.**
Save first. Back by itself suppresses gameplay input.

## Browser builder

[Open the OpenSpyroX Builder](https://siamesedreaming.github.io/OpenSpyroX/)
in a regular desktop Chrome or Edge window. Allow 8 GB of free space for
temporary files and output. Private browsing may limit storage.

1. Select your own US **SCUS-94228** BIN and the matching single-track
   MODE2/2352 CUE. The BIN filename must match the name in the CUE.
2. Choose **Original Xbox (.zip)** or **xemu (.iso)** under **Build for**.
3. Click **Build Xbox files** and keep the tab open until all four files
   are verified. The browser processes your disc locally.

**Original Xbox** — Extract `OpenSpyroX.zip`. Back up your saves and copy
the entire OpenSpyroX folder to a writable location on your homebrew-enabled
Xbox. Launch `default.xbe` normally.

**xemu** — Download `OpenSpyroX-xemu.iso`. In a [configured xemu](https://xemu.app/docs/required-files/)
installation, select **Machine → Load Disc**, choose the downloaded ISO and
select **Machine → Reset**. The ISO is already in Xbox disc format (XISO).
Use this option for emulator audio even if you already have the Xbox ZIP.

The xemu executable uses stereo PCM and unmutes the emulated AC97 mixer.
Boot and sound were confirmed on xemu 0.8.141 for Windows with the test
executable. Extended gameplay and save persistence in xemu remain unverified.

The browser edition uses alternate lettering for the optional cinematic
reflections. See [builder development and tests](web/README.md).

## Build from source

Use Linux x86-64 with paths without spaces. You need a configured
[nxdk](https://github.com/XboxDev/nxdk) checkout with SDL support. The SDK
revision used for local testing is `848bc0e9b4cfbc07905b95acd63d7a08f82f89dc`.
Install Git, Bash, GNU Make, a C/C++ toolchain with ASan and UBSan, Clang,
CMake, Python 3.10+, uv, curl, xz, pkg-config and a Vulkan implementation
for the headless asset capture. The upstream
[setup script](https://github.com/theMagicalKarp/open-spyro/blob/6f64e44ba28746121c8816b9862a0b620e74bf03/tools/native_setup.sh)
lists the Linux development packages for SDL.

Bring your own US **SCUS-94228** disc dump. The CUE must reference a single
MODE2/2352 BIN in the same directory, starting at 00:00:00. The supported BIN
has SHA-256 `fc866b2a02e010a6658f8af2de28bb3001eb33513e5924af014e35643c6dee37`.
Other revisions and multi-track layouts are rejected.

Run from the repository root. The first build needs network access unless
sources and tools are already cached.

```bash
export NXDK_DIR=/absolute/path/to/nxdk
uv venv --python 3.12 build/art-env
uv pip install --python build/art-env/bin/python numpy==1.26.4 opencv-python-headless==4.11.0.86
export ASSET_PYTHON="$PWD/build/art-env/bin/python"
bash xbox/build.sh /path/to/SCUS-94228.cue
bash xbox/tests/smoke.sh
```

The build fetches the [pinned upstream commit](xbox/upstream/source_commit.txt)
and its submodules, builds the host and translated game, converts the disc
and regenerates the local tables. The game model and font come from a
headless run with memory cards disabled. Cinematic animation and lighting
controls live in `xbox/assets/animation/`. The build checks generated files
against the manifests in `xbox/tests/`. No prepared Xbox objects are required.

For a local Xbox installation, put these four files together in one writable
game directory. Use the generated CUE, which points to the converted data.

- `xbox/game/bin/default.xbe`
- `build/local-assets/Data.pak`
- `build/local-assets/Audio.pak`
- `build/local-assets/SCUS-94228.cue`

Keep the original dump separate. Existing installations retain the title ID
and profile paths. Back up saves before testing an alpha.

For incremental frontend builds, run `bash xbox/build.sh` after a successful
full build. Use `REBUILD_WORKER=1 bash xbox/build.sh` for worker header
changes. Repeat the full command with the CUE after generator or input changes.
If pack verification fails, move the existing `build/local-assets/` directory
aside before rebuilding.

For the emulator executable, run `XBOX_BUILD=xemu bash xbox/build.sh`
after a successful full build. The output is `xbox/host-build/xemu/default.xbe`.
Use it in place of the hardware executable when creating an XISO with
[extract-xiso](https://github.com/XboxDev/extract-xiso) and the three
generated data files. Keep all four at the root of the image.

Both public targets start the game directly. See
[developer builds and Xbox validation](xbox/tests/README.md) for the separate
test configuration.

## Source and attribution

The build reads the shared game interfaces and native data loader header directly
from [this revision of open-spyro](https://github.com/theMagicalKarp/open-spyro/tree/6f64e44ba28746121c8816b9862a0b620e74bf03).
Git fetches it into the ignored `build/upstream/` directory. The commit is
pinned in [source_commit.txt](xbox/upstream/source_commit.txt) so changes to
upstream's default branch do not change the build.

To run host tests independently, use `bash xbox/tests/smoke.sh`. The first
run fetches the pinned source if needed. It requires no disc or Xbox SDK.
Keep local edits outside the upstream checkout. The build stops if the
revision or tracked source differs from the pin.

- `xbox/game/` contains the Xbox frontend, shaders and integration code.
- `xbox/renderer/` handles native rendering and interpolation.
- `xbox/codegen/`, `xbox/translation/` and `xbox/assets/` generate local build inputs.
- `xbox/campaign/`, `xbox/persistence/` and `xbox/tests/` cover automation and validation.

Retain the upstream [CC0 notice](LICENSE) and individual source notices.
[PsyZ](https://github.com/Xeeynamo/psyz), nxdk, the wasm2c runtime, game data
and third-party media have separate terms. Keep generated assets, disc images,
recordings, personal profiles, logs and build products out of Git.

## Project notice

OpenSpyroX is an unofficial, fan-made port for the original Xbox. It builds
on the preservation, research and educational work of the
[open-spyro project](https://github.com/theMagicalKarp/open-spyro).

OpenSpyroX is independent of Sony Interactive Entertainment, Insomniac Games,
Microsoft and their respective subsidiaries and affiliates. None of these
companies has authorized, sponsored or endorsed this project.

*Spyro the Dragon*, Xbox and all associated names, characters, logos and
assets belong to their respective rights holders. The repository does not
include the original game disc image or the converted game and audio packs.
You must supply your own supported disc dump. Both the browser builder and
the source build process that dump locally.
