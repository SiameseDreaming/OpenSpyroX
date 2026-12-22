# Developer builds and Xbox validation

The default build is for normal play. Quick Start is compiled only into
developer builds. After the [source build](../../README.md#build-from-source)
run the following from the repository root.

```bash
XBOX_BUILD=dev bash xbox/build.sh
```

Use `xbox/host-build/dev/default.xbe` with the generated game files in a
separate folder on the Xbox. The developer executable shares the game's
save identity. Launching it normally can access your saves. Only the assisted
campaign uses isolated QA files.

Run `bash xbox/build.sh` to switch back to release. The public executable
remains at `xbox/game/bin/default.xbe`. The Windows builder rejects developer
executables.

## Assisted campaign

To run the assisted campaign, hold the right stick button (R3) during launch.
Release it at
Quick Start. Hold both stick buttons together and press B. Leave the triggers
released. This mode uses disposable QA files and exercises scripted progression,
combat, travel, flights, endings and save recovery. It does not prove that
a player can complete the campaign unaided.

Collect `Campaign.csv`, `Checks.txt`, `TraceA.csv`, `TraceB.csv`, `Native.txt`,
`AudioStart.txt` and `Audio.txt` from one full run in a separate folder.

```bash
python3 xbox/tests/results.py /path/to/exports
```

The validator rejects incomplete runs and audio starvation. Host tests cannot
establish Xbox frame pacing, audible quality or visual correctness.
