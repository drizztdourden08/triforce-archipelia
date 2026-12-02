#!/usr/bin/env bash
# (Archipelia) Add the "sources" paragraph to a release's notes, once: the Windows tools zips carry LGPL-2.1 (FFmpeg, libusb)
# and GPL-2.0 (unicorn) binaries, and this says where their source is.
# Usage: release_sources_note.sh <tag>     Needs gh, with GH_TOKEN (contents: write) and GH_REPO.
set -euo pipefail
tag=${1:?usage: release_sources_note.sh <tag>}
marker='<!-- windows-sources -->'
body=$(gh release view "$tag" --json body --jq .body)
if grep -qF -- "$marker" <<<"$body"; then
    echo "$tag: the sources paragraph is already there"
    exit 0
fi
repo=${GH_REPO:-$GITHUB_REPOSITORY}
note="$marker
**Sources.** The Windows tools zips include parts under the LGPL-2.1 and GPL-2.0, built from their official sources: this
release's source archive (https://github.com/$repo/archive/refs/tags/$tag.tar.gz) holds the build scripts and versions that
made them; FFmpeg and dav1d (https://ffmpeg.org/releases/, https://code.videolan.org/videolan/dav1d); libusb
(https://github.com/libusb/libusb/releases); SDL (https://github.com/libsdl-org/SDL/releases); Python packages, including
unicorn, as sdists on https://pypi.org. The licenses sit beside each in the tools zips."
printf '%s\n\n%s\n' "$body" "$note" | gh release edit "$tag" --notes-file -
echo "$tag: sources paragraph added"
