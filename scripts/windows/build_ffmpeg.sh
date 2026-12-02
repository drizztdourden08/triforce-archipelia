#!/bin/bash
# Cross-builds FFmpeg (static, LGPL) with dav1d for Windows x86_64 on a Linux runner, with llvm-mingw: the folder
# nx2/build.py finds under cpm\ffmpeg\ (include\, lib\{avcodec,swscale,swresample,avutil}.lib, the licenses).
# Configured like scripts/linux/deps.sh, plus --target-os=mingw32. dav1d's objects are merged into avcodec.lib
# (build.py links only those four libraries).
#
#   build_ffmpeg.sh --dav1d <dav1d tarball> --ffmpeg <ffmpeg tarball> --llvm-mingw <root> --out <dir> [--name <folder>]
#
# The tarballs must already be fetched and checked (scripts/windows/fetch_deps.py). Needs on PATH: meson, ninja, nasm, make,
# tar. The result is <out>/<name> (default 9.0.2-dav1d-1.5.4-windows-amd64: no "linux" in it, build.py line 1184).
# Everything is built at fixed absolute paths, so the same inputs give the same bytes.
set -euo pipefail

NAME=9.0.2-dav1d-1.5.4-windows-amd64
while [ $# -gt 0 ]; do
    case $1 in
        --dav1d) DAV1D_TAR=$2 ;;
        --ffmpeg) FFMPEG_TAR=$2 ;;
        --llvm-mingw) LLVM=$2 ;;
        --out) OUT=$2 ;;
        --name) NAME=$2 ;;
        *) echo "unknown argument: $1" >&2; exit 2 ;;
    esac
    shift 2
done
for v in DAV1D_TAR FFMPEG_TAR LLVM OUT; do
    [ -n "${!v:-}" ] || { echo "missing argument for $v (see the header)" >&2; exit 2; }
done
DAV1D_TAR=$(realpath "$DAV1D_TAR"); FFMPEG_TAR=$(realpath "$FFMPEG_TAR"); LLVM=$(realpath "$LLVM")
mkdir -p "$OUT"; OUT=$(realpath "$OUT")

# fixed locations: the paths can end up in the objects
W=/tmp/triforce-win-ffmpeg-build
P=/tmp/triforce-win-ffmpeg-prefix
TRIPLE=x86_64-w64-mingw32
export PATH="$LLVM/bin:$PATH"
export SOURCE_DATE_EPOCH=1700000000 TZ=UTC LC_ALL=C
JOBS=$(nproc)
rm -rf "$W" "$P"
mkdir -p "$W/dav1d" "$W/ffmpeg" "$P"
tar -xf "$DAV1D_TAR" -C "$W/dav1d" --strip-components=1
tar -xf "$FFMPEG_TAR" -C "$W/ffmpeg" --strip-components=1

PREFIX_MAP="-ffile-prefix-map=$W=/src -ffile-prefix-map=$P=/prefix"

cat > "$W/cross.ini" <<INI
[binaries]
c = '$TRIPLE-clang'
cpp = '$TRIPLE-clang++'
ar = 'llvm-ar'
ranlib = 'llvm-ranlib'
strip = 'llvm-strip'
windres = '$TRIPLE-windres'

[built-in options]
c_args = ['-ffile-prefix-map=$W=/src', '-ffile-prefix-map=$P=/prefix']

[host_machine]
system = 'windows'
cpu_family = 'x86_64'
cpu = 'x86_64'
endian = 'little'
INI

# ---- dav1d ----
(cd "$W/dav1d" && meson setup build --cross-file "$W/cross.ini" --prefix="$P" --libdir=lib --buildtype=release \
    --default-library=static -Denable_tools=false -Denable_tests=false -Denable_examples=false \
    && ninja -C build install)

# ---- FFmpeg ----
(cd "$W/ffmpeg" && PKG_CONFIG_LIBDIR="$P/lib/pkgconfig" ./configure --prefix="$P" --pkg-config-flags=--static \
    --enable-cross-compile --arch=x86_64 --target-os=mingw32 \
    --cc="$TRIPLE-clang" --cxx="$TRIPLE-clang++" --ar=llvm-ar --ranlib=llvm-ranlib --nm=llvm-nm --strip=llvm-strip \
    --windres="$TRIPLE-windres" --extra-cflags="$PREFIX_MAP" \
    --enable-static --disable-shared --disable-programs --disable-doc --disable-network --disable-autodetect \
    --disable-everything --disable-avformat --disable-avfilter --disable-avdevice \
    --enable-avcodec --enable-swscale --enable-swresample --enable-avutil \
    --enable-libdav1d --enable-decoder=vp8,vp9,libdav1d --enable-parser=vp8,vp9,av1 \
    && make -j"$JOBS" && make install)

# ---- the layout: include\, lib\<name>.lib (dav1d inside avcodec), the licenses ----
D=$OUT/$NAME
rm -rf "$D"
mkdir -p "$D/lib" "$D/licenses"
cp -r "$P/include" "$D/include"
rm -rf "$D/include/dav1d"   # (avcodec.lib carries dav1d; the game never includes its headers)
printf 'create %s\naddlib %s\naddlib %s\nsave\nend\n' "$D/lib/avcodec.lib" "$P/lib/libavcodec.a" "$P/lib/libdav1d.a" | llvm-ar -M
for l in swscale swresample avutil; do
    cp "$P/lib/lib$l.a" "$D/lib/$l.lib"
done
cp "$W/ffmpeg/COPYING.LGPLv2.1" "$D/licenses/FFmpeg-COPYING.LGPLv2.1"
cp "$W/ffmpeg/LICENSE.md" "$D/licenses/FFmpeg-LICENSE.md"
cp "$W/dav1d/COPYING" "$D/licenses/dav1d-COPYING"
for l in avcodec swscale swresample avutil; do
    [ -s "$D/lib/$l.lib" ] || { echo "$l.lib is missing or empty" >&2; exit 1; }
done
rm -rf "$W" "$P"
echo "FFmpeg built into $D"
