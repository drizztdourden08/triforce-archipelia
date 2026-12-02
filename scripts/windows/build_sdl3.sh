#!/bin/bash
# SDL3.dll with libusb (Switch 2 pads over USB need it), cross-built with llvm-mingw on a Linux runner.
# Inputs are already fetched and checked (scripts/windows/fetch_deps.py): this script downloads nothing.
#
#   build_sdl3.sh --sdl-tar <SDL3-x.y.z.tar.gz> --libusb-7z <libusb-1.0.30.7z> --libusb-src <libusb-1.0.30.tar.bz2> --llvm-mingw <root> --out <dir>
#
#   --sdl-tar     the official libsdl-org source tarball (3.4.20, as third_party/sdl2/VERSION.txt says)
#   --libusb-7z   libusb's official release 7z (include/libusb.h, MinGW64 dll and import lib)
#   --libusb-src  libusb's source release, for its COPYING (the 7z has none)
#   --llvm-mingw  an llvm-mingw root with bin/x86_64-w64-mingw32-clang (the Linux-host build)
#   --out         receives SDL3.dll, libusb-1.0.dll and libusb-COPYING (the source release's COPYING, LGPL-2.1)
#
# SDL loads libusb-1.0.dll by name at run time (SDL_HIDAPI_LIBUSB_SHARED), so it must sit beside SDL3.dll.
# Needs cmake, ninja and 7z on PATH.
set -euo pipefail

SDL_TAR= LIBUSB_7Z= LIBUSB_SRC= LLVM= OUT=
while [ $# -gt 0 ]; do
  case "$1" in
    --sdl-tar) SDL_TAR=$2 ;;
    --libusb-7z) LIBUSB_7Z=$2 ;;
    --libusb-src) LIBUSB_SRC=$2 ;;
    --llvm-mingw) LLVM=$2 ;;
    --out) OUT=$2 ;;
    *) echo "unknown argument: $1" >&2; exit 2 ;;
  esac
  shift 2
done
for v in SDL_TAR LIBUSB_7Z LIBUSB_SRC LLVM OUT; do
  [ -n "${!v}" ] || { echo "missing argument for $v" >&2; exit 2; }
done
for t in cmake ninja 7z; do
  command -v "$t" >/dev/null || { echo "$t not found on PATH" >&2; exit 1; }
done
CC=$LLVM/bin/x86_64-w64-mingw32-clang
[ -x "$CC" ] || { echo "no compiler at $CC" >&2; exit 1; }

# A fixed work path keeps embedded paths, so the same inputs give the same bytes.
WORK=${SDL3_WORK:-/tmp/triforce-sdl3}
rm -rf "$WORK"
mkdir -p "$WORK/src" "$WORK/usb" "$OUT"
tar -xzf "$SDL_TAR" -C "$WORK/src" --strip-components=1
7z x -y -o"$WORK/usb" "$LIBUSB_7Z" >/dev/null

USB_H=$(find "$WORK/usb" -path '*include/libusb.h' | head -n1)
USB_DLL=$(find "$WORK/usb" -ipath '*MinGW64/dll/libusb-1.0.dll' | head -n1)
USB_IMP=$(find "$WORK/usb" -ipath '*MinGW64/static/libusb-1.0.dll.a' | head -n1)
mkdir -p "$WORK/usb-src"
tar -xjf "$LIBUSB_SRC" -C "$WORK/usb-src" --strip-components=1
USB_COPYING=$WORK/usb-src/COPYING
[ -f "$USB_COPYING" ] || USB_COPYING=
for f in "$USB_H" "$USB_DLL" "$USB_IMP" "$USB_COPYING"; do
  [ -n "$f" ] || { echo "libusb 7z is missing an expected file" >&2; exit 1; }
done

export SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-1767225600}
cmake -S "$WORK/src" -B "$WORK/build" -G Ninja \
  -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=x86_64 \
  -DCMAKE_C_COMPILER="$CC" -DCMAKE_CXX_COMPILER="$LLVM/bin/x86_64-w64-mingw32-clang++" \
  -DCMAKE_RC_COMPILER="$LLVM/bin/x86_64-w64-mingw32-windres" \
  -DCMAKE_BUILD_TYPE=Release \
  -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF \
  -DSDL_HIDAPI_LIBUSB=ON -DSDL_HIDAPI_LIBUSB_SHARED=ON \
  -DLibUSB_INCLUDE_PATH="$(dirname "$USB_H")" -DLibUSB_LIBRARY="$USB_IMP"
cmake --build "$WORK/build" --target SDL3-shared

cp "$WORK/build/SDL3.dll" "$OUT/SDL3.dll"
"$LLVM/bin/llvm-strip" "$OUT/SDL3.dll" 2>/dev/null || true
cp "$USB_DLL" "$OUT/libusb-1.0.dll"
cp "$USB_COPYING" "$OUT/libusb-COPYING"
echo "SDL3 built: $(ls "$OUT" | tr '\n' ' ')"
