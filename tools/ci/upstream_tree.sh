#!/usr/bin/env bash
# Kaeporalia: the Triforce Project's tree at the merge-base of this checkout and upstream/main, unpacked into $1.
# Read-only: it fetches from upstream and never pushes. docs/archipelia/regression-ci.md
set -euo pipefail
dest=$1
# (Git bash on Windows is handed a drive path from $RUNNER_TEMP: GNU tar reads "D:" as a remote host)
command -v cygpath >/dev/null 2>&1 && dest=$(cygpath -u "$dest")
git remote get-url upstream >/dev/null 2>&1 || git remote add upstream https://git.triforceproject.com/triforce/source
git fetch --quiet --no-tags upstream main
base=$(git merge-base HEAD upstream/main)
echo "upstream merge-base: $base"
mkdir -p "$dest"
git archive "$base" | tar -x -C "$dest"
