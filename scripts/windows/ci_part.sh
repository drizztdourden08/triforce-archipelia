#!/bin/bash
# One compiled Windows part for the release workflow: from the windows-parts release when its recipe key is there, else built
# here with the pinned sources (Linux runner, llvm-mingw's Linux-host build). Game-free.
#
#   scripts/windows/ci_part.sh <ffmpeg|sdl3> <work>
#
# <work>/built/<part>/   the part, unpacked (what scripts/windows/assemble_deps.py --built reads)
# <work>/new/            TriforceWin-<part>-<key>.zip, only for a part that had to be built (windows_parts.py put uploads these)
# Needs GH_TOKEN and GITHUB_REPOSITORY (windows_parts.py get), and meson, ninja, nasm, cmake, 7z, unzip on PATH.
set -euo pipefail
part=${1:?usage: ci_part.sh <ffmpeg|sdl3> <work>}
mkdir -p "${2:?usage: ci_part.sh <ffmpeg|sdl3> <work>}"
work=$(realpath "$2")
here=$(dirname "$(realpath "$0")")
key=$(python3 -I "$here/windows_parts.py" key "$part")
out=$work/built/$part
mkdir -p "$out" "$work/new"

if python3 -I "$here/windows_parts.py" get "$part" "$key" "$work/got"; then
    unzip -q "$work/got/TriforceWin-$part-$key.zip" -d "$out"
    echo "$part: reused windows-parts $key"
    exit 0
fi
echo "$part: not on windows-parts as $key, building it"

src=$work/src
mkdir -p "$work/llvm"
case $part in
    ffmpeg) python3 -I "$here/fetch_deps.py" "$src" llvm-mingw-linux ffmpeg-src dav1d-src ;;
    sdl3) python3 -I "$here/fetch_deps.py" "$src" llvm-mingw-linux sdl3-src libusb libusb-src ;;
    *) echo "unknown part: $part" >&2; exit 2 ;;
esac
tar -xf "$src"/llvm-mingw-*-ubuntu-22.04-x86_64.tar.xz -C "$work/llvm" --strip-components=1
case $part in
    ffmpeg) "$here/build_ffmpeg.sh" --dav1d "$src"/dav1d-*.tar.gz --ffmpeg "$src"/ffmpeg-*.tar.xz --llvm-mingw "$work/llvm" --out "$out" ;;
    sdl3) "$here/build_sdl3.sh" --sdl-tar "$src"/SDL3-*.tar.gz --libusb-7z "$src"/libusb-*.7z --libusb-src "$src"/libusb-*.tar.bz2 --llvm-mingw "$work/llvm" --out "$out" ;;
esac
python3 -I "$here/zip_part.py" "$out" "$work/new/TriforceWin-$part-$key.zip"
