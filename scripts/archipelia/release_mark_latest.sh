#!/usr/bin/env bash
# (Archipelia) Make a release "latest" only when every pipeline's files are on it.
# Usage: release_mark_latest.sh <tag>
# Env: EXPECT_LINUX, EXPECT_WINDOWS, EXPECT_ARCHIPELIA: space-separated asset names; empty = that pipeline is off.
# Releases are made with --latest=false. Each release workflow calls this at its end; assets still missing means
# another workflow finishes later and calls it again, so that is exit 0 with a notice.
set -euo pipefail
tag=${1:?usage: release_mark_latest.sh <tag>}
if [[ $tag == *-* ]]; then
    echo "$tag is a prerelease: not marked latest"
    exit 0
fi
have=$(gh release view "$tag" --json assets --jq '.assets[].name')
missing=()
for name in ${EXPECT_LINUX:-} ${EXPECT_WINDOWS:-} ${EXPECT_ARCHIPELIA:-}; do
    grep -qxF -- "$name" <<<"$have" || missing+=("$name")
done
if ((${#missing[@]})); then
    echo "::notice::$tag is not latest yet, missing: ${missing[*]}"
    exit 0
fi
gh release edit "$tag" --latest
echo "$tag is now latest"
