#!/usr/bin/env bash
# Fetch only the pinned source tree. Host tests do not need the disc or SDK.
set -euo pipefail
cd "$(dirname "$0")/../.."
rev=$(cat xbox/upstream/source_commit.txt)
up=build/upstream
if [[ ! -e "$up/.git" ]]; then
    git init -q "$up"
    git -C "$up" remote add origin https://github.com/theMagicalKarp/open-spyro.git
fi
if ! git -C "$up" rev-parse --verify -q HEAD >/dev/null; then
    git -C "$up" fetch --depth=1 origin "$rev"
    git -C "$up" checkout --detach "$rev"
fi
cd "$up"
[[ $(git rev-parse HEAD) == "$rev" ]] || { echo "Expected upstream $rev" >&2; exit 1; }
git diff --exit-code HEAD --ignore-submodules=all
