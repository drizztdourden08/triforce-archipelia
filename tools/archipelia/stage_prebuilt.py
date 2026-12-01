"""Archipelia: stage the prebuilt runtime DLLs a git checkout lacks (.gitignore leaves out *.dll).

    py -3 -I tools/archipelia/stage_prebuilt.py --tools <tools release folder> [--root <source root>] [--sdl3 <folder>]

Copies SDL2.dll and SDL3.dll (third_party/sdl2) and renhdrum.dll (third_party/renhdrum) from the tools release into the same
paths under the source root (default: the repo root), where nx2/build.py looks for them. A file missing from the tools
release is skipped. Refuses when the release's third_party/sdl2/VERSION.txt differs from the checkout's. Safe to run again:
a file already identical is left alone. To build renhdrum.dll from source instead, use scripts/renhdrum.py.

The v0.9.0 tools release has no SDL3.dll, and libsdl's own Windows SDL3 is built without libusb, so neither sees a
Switch 2 controller over USB. --sdl3 takes a folder holding the SDL3.dll and libusb-1.0.dll Brock builds (SDL 3.4.14 with
SDL_HIDAPI_LIBUSB=ON, libusb 1.0.30's own release; Brock's packages/modules/input/native/prebuilds/win32-x64). Both are
checked against the SHA-256 pins below, a mismatch is refused, and both go to third_party/sdl2/.
"""
import argparse
import filecmp
import os
import hashlib
import shutil
import sys

FILES = (
    "third_party/sdl2/SDL2.dll",
    "third_party/sdl2/SDL3.dll",
    "third_party/renhdrum/renhdrum.dll",
)
VERSION = "third_party/sdl2/VERSION.txt"
SDL3_PINS = {   # Brock's input addon prebuild: sdl3 3.4.14, libusb 1.0.30 (its package.json pins)
    "SDL3.dll": "e7f54a0ceda463843bde837e42a08e215f03cd30a5f58150678ee1e6b4cec635",
    "libusb-1.0.dll": "7cbf37e76dae9c840c7e8dbf7348ee8897dcc86c8ba45e46ada60b89411569f7",
}


def read_version(path):
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        return f.read().replace("\r\n", "\n").strip()


def place(data, dst, rel):
    if os.path.isfile(dst):
        with open(dst, "rb") as f:
            if f.read() == data:
                print("skipped (already the same): " + rel)
                return
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with open(dst, "wb") as f:
        f.write(data)
    print("copied: " + rel)


def stage_sdl3(folder, root):
    """SDL3.dll and libusb-1.0.dll from the folder into the source root; exits when either is not the pinned build."""
    blobs = {}
    for name, want in SDL3_PINS.items():
        path = os.path.join(folder, name)
        if not os.path.isfile(path):
            sys.exit("stage_prebuilt: no %s in %s; refusing." % (name, folder))
        with open(path, "rb") as f:
            blobs[name] = f.read()
        got = hashlib.sha256(blobs[name]).hexdigest()
        if got != want:
            sys.exit("stage_prebuilt: %s is not the pinned build; refusing.\n  sha256 %s\n  want   %s" % (path, got, want))
    for name, data in blobs.items():
        rel = "third_party/sdl2/" + name
        place(data, os.path.join(root, rel), rel)


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--tools", required=True, help="the tools release folder")
    ap.add_argument("--sdl3", help="folder with Brock's SDL3.dll and libusb-1.0.dll, checked against the pins")
    ap.add_argument("--root", default=os.path.dirname(os.path.dirname(here)), help="the source root (default: the repo root)")
    a = ap.parse_args()
    tools, root = os.path.abspath(a.tools), os.path.abspath(a.root)
    if not os.path.isdir(tools):
        sys.exit("stage_prebuilt: no such tools folder: " + tools)

    ours, theirs = os.path.join(root, VERSION), os.path.join(tools, VERSION)
    if not os.path.isfile(ours):
        sys.exit("stage_prebuilt: this checkout has no " + VERSION + " (" + root + ")")
    if not os.path.isfile(theirs):
        sys.exit("stage_prebuilt: the tools release has no " + VERSION + " (" + tools + "); refusing to guess its SDL version")
    if read_version(ours) != read_version(theirs):
        sys.exit("stage_prebuilt: SDL version differs; refusing.\n  checkout:      %s\n  tools release: %s"
                 % (read_version(ours).replace("\n", " | "), read_version(theirs).replace("\n", " | ")))

    for rel in FILES:
        src, dst = os.path.join(tools, rel), os.path.join(root, rel)
        if not os.path.isfile(src):
            print("skipped (not in the tools release): " + rel)
        elif os.path.isfile(dst) and filecmp.cmp(src, dst, shallow=False):
            print("skipped (already the same): " + rel)
        else:
            os.makedirs(os.path.dirname(dst), exist_ok=True)
            shutil.copyfile(src, dst)
            print("copied: " + rel)
    if a.sdl3:
        stage_sdl3(os.path.abspath(a.sdl3), root)


if __name__ == "__main__":
    main()
