# OpenSpyroX Alpha

An original Xbox port based on open-spyro. See [upstream revision](xbox/upstream/source_commit.txt)
and [LICENSE](LICENSE). Retain individual source notices. Game data, third-party
media and the external SDK are separate from the upstream CC0 notice.

## Source layout

- `include/` contains shared game interfaces.
- `xbox/game/` contains the Xbox frontend, shaders and integration code.
- `xbox/renderer/` contains native rendering and interpolation.
- `xbox/campaign/`, `xbox/persistence/` and `xbox/tests/` cover isolated automation and validation.

The public label is **OpenSpyroX Alpha**. Use Git commits for revision history.
Keep build products, recordings, personal profiles and test exports out of Git.

## Build

This platform snapshot requires a prepared local input tree. The manifest
`xbox/tests/inputs.sha256` lists the translated worker, runtime headers,
generated tables and four compiled dependencies. The upstream translation
and asset generation pipeline is still outstanding. A retail disc alone
is insufficient to build from this snapshot.

Use Bash, GNU make, Python 3.10+, a host C compiler with ASan and UBSan, and
a configured nxdk. The tested SDK revision is 848bc0e9b4cfbc07905b95acd63d7a08f82f89dc.
Set NXDK_DIR to the absolute SDK directory and run from the repository root.

```sh
python3 xbox/tests/prepare.py /path/to/prepared/inputs
bash xbox/tests/smoke.sh
bash xbox/build.sh
```

The executable is `xbox/game/bin/default.xbe`. Set REBUILD_WORKER=1 when
changing worker headers. Existing installations retain their title ID,
profile paths and game-data filename compatibility.

## Validate on Xbox

Launch normally without holding buttons. For the isolated assisted campaign,
hold R3 during launch, release at Quick Start, then hold both stick buttons
and press B. Collect the files from a single full run in a separate directory.
The reports use descriptive names such as Campaign.csv, Native.txt and Audio.txt.

```sh
python3 xbox/tests/results.py /path/to/exports
```

Host tests cannot establish Xbox frame pacing, audible quality or visual
correctness. Extended stability, unaided campaign completion and coverage
of every gameplay interaction remain unverified.
