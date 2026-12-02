"""The pinned downloads of the Windows release build (I-52): data only, one entry per part.

Every url is https and official; size and SHA-256 were measured on the download itself. scripts/windows/fetch_deps.py
checks both. Change a pin and its size and hash together (a part whose bytes differ stops the build).

Kinds: "file" (used as downloaded), "source" (a source archive to build from), "commit" (the archive of a source
commit: the commit id is the pin, the archive hash guards the on-demand tarball). The tools' Python wheels are not
here: scripts/windows/python-wheels.lock holds their hashes. wgpu-native is not pinned (deferred).
"""
import importlib.util
import os

_HERE = os.path.dirname(os.path.abspath(__file__))


def _llvm_windows():
    """The Windows llvm-mingw pin, from make_setup_parts.LLVM (the one place it is written): (sha256, size, folder, url)"""
    path = os.path.join(os.path.dirname(_HERE), "make_setup_parts.py")
    spec = importlib.util.spec_from_file_location("make_setup_parts", path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m.LLVM


_LLVM_SHA, _LLVM_SIZE, _LLVM_FOLDER, _LLVM_URL = _llvm_windows()
LLVM_MINGW_VERSION = _LLVM_URL.split("/download/")[1].split("/")[0]   # (the Linux-host tarball must be the same version)

PYTHON_VERSION = "3.14.10"
SDL3_VERSION = "3.4.20"
SDL2_COMPAT_VERSION = "2.32.74"
LIBUSB_VERSION = "1.0.30"
FFMPEG_VERSION = "9.0.2"
DAV1D_VERSION = "1.5.4"

# name: dict(kind, url, size, sha256; "folder" = the top folder of an archive; "commit", "tag", "dest" = where it goes in cpm/)
PARTS = {
    "llvm-mingw-windows": dict(
        kind="file", url=_LLVM_URL, size=_LLVM_SIZE, sha256=_LLVM_SHA, folder=_LLVM_FOLDER),
    "llvm-mingw-linux": dict(
        kind="file",
        url="https://github.com/mstorsjo/llvm-mingw/releases/download/%s/llvm-mingw-%s-ucrt-ubuntu-22.04-x86_64.tar.xz"
            % (LLVM_MINGW_VERSION, LLVM_MINGW_VERSION),
        size=84104244, sha256="919380403de87dca3c581c2053230cd298af5e891286628ba0613b7fed370926",
        folder="llvm-mingw-%s-ucrt-ubuntu-22.04-x86_64" % LLVM_MINGW_VERSION),
    "python-nupkg": dict(
        kind="file",
        url="https://api.nuget.org/v3-flatcontainer/python/%s/python.%s.nupkg" % (PYTHON_VERSION, PYTHON_VERSION),
        size=15589216, sha256="f54ba67c9951c3d773ea47d2bb095150c037c399f0423a968bcda22809241784"),
    "sdl2-compat": dict(
        kind="file",
        url="https://github.com/libsdl-org/sdl2-compat/releases/download/release-%s/sdl2-compat-%s-win32-x64.zip"
            % (SDL2_COMPAT_VERSION, SDL2_COMPAT_VERSION),
        size=1273703, sha256="94a0184bc2d0670151a023656fb58e8f722fc001bda3a6a424234c88c5501cc0"),
    "libusb": dict(
        kind="file",
        url="https://github.com/libusb/libusb/releases/download/v%s/libusb-%s.7z" % (LIBUSB_VERSION, LIBUSB_VERSION),
        size=7484182, sha256="7fb1dfec805b97983763d7d0ae244320da12add1003d4249c96cc4d586398c79"),
    "sdl3-src": dict(
        kind="source",
        url="https://github.com/libsdl-org/SDL/releases/download/release-%s/SDL3-%s.tar.gz" % (SDL3_VERSION, SDL3_VERSION),
        size=15656494, sha256="f3bb06f55bed9557227a700af2ea62e49497ebdf58037732a731a5fb3ef8581f"),
    "ffmpeg-src": dict(
        kind="source", url="https://ffmpeg.org/releases/ffmpeg-%s.tar.xz" % FFMPEG_VERSION,
        size=12040788, sha256="8c3850283eb25fa026482078a04051e0be17347b09ef81a0849bec15a96e002e"),
    "dav1d-src": dict(
        kind="source",
        url="https://code.videolan.org/videolan/dav1d/-/archive/%s/dav1d-%s.tar.gz" % (DAV1D_VERSION, DAV1D_VERSION),
        size=1748189, sha256="a1d5b63d2d38ec9bd03acf643caa51fa22edd1e89c5a109c4807717216bbec07"),
    # (the three cpm headers trees, at the commits windows-builder.yml pinned; "dest" is their place under tools/)
    "vulkan-headers": dict(
        kind="commit", tag="v1.4.345", commit="74d8a6cb930c68ef617b202c3ff3c59d919e086b",
        url="https://github.com/KhronosGroup/Vulkan-Headers/archive/74d8a6cb930c68ef617b202c3ff3c59d919e086b.tar.gz",
        size=3029927, sha256="75967a8288ff16044a86d1af462b96d2e75c435937efb75f2bb4102ab0382f29",
        dest="cpm/vulkanheaders/v1.4.345"),
    "spirv-headers": dict(
        kind="commit", tag="vulkan-sdk-1.4.341.0", commit="04f10f650d514df88b76d25e83db360142c7b174",
        url="https://github.com/KhronosGroup/SPIRV-Headers/archive/04f10f650d514df88b76d25e83db360142c7b174.tar.gz",
        size=561661, sha256="1b220e3eec1714f0451b0e3652979bd280edf10893f617837b88e6359a804ded",
        dest="cpm/spirv-headers/vulkan-sdk-1.4.341.0"),
    "vma": dict(
        kind="commit", tag="v3.3.0", commit="1d8f600fd424278486eade7ed3e877c99f0846b1",
        url="https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator/archive/1d8f600fd424278486eade7ed3e877c99f0846b1.tar.gz",
        size=962421, sha256="04b278f5a185ef75a7ea988e0e76ddd0b2f2186bf56dd90625159972a47dcb3b",
        dest="cpm/vulkanmemoryallocator/v3.3.0"),
}
