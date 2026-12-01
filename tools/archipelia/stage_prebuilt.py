"""Archipelia: stage the prebuilt runtime DLLs a git checkout lacks (.gitignore leaves out *.dll).

    py -3 -I tools/archipelia/stage_prebuilt.py --tools <tools release folder> [--root <source root>] [--sdl3 <SDL3 zip>]

Copies SDL2.dll and SDL3.dll (third_party/sdl2) and renhdrum.dll (third_party/renhdrum) from the tools release into the same
paths under the source root (default: the repo root), where nx2/build.py looks for them. A file missing from the tools
release is skipped. Refuses when the release's third_party/sdl2/VERSION.txt differs from the checkout's. Safe to run again:
a file already identical is left alone. To build renhdrum.dll from source instead, use scripts/renhdrum.py.

The v0.9.0 tools release has no SDL3.dll. --sdl3 takes libsdl's own release zip (SDL3_URL), checks its size and SHA-256
against the pin below and copies its SDL3.dll in; a zip that does not match is refused.
"""
import argparse
import filecmp
import os
import hashlib
import shutil
import sys
import zipfile

FILES = (
    "third_party/sdl2/SDL2.dll",
    "third_party/sdl2/SDL3.dll",
    "third_party/renhdrum/renhdrum.dll",
)
VERSION = "third_party/sdl2/VERSION.txt"
SDL3_DLL = "third_party/sdl2/SDL3.dll"
SDL3_URL = "https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20-win32-x64.zip"
SDL3_SIZE = 1166032
SDL3_SHA256 = "368bed8b24e44ad9ea372990814f2343fcfb9e468abb7f8f4a3bc146c7304752"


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


def stage_sdl3(zip_path, root):
    """The pinned SDL3 zip's SDL3.dll into the source root; exits on a zip that is not the pinned one."""
    with open(zip_path, "rb") as f:
        raw = f.read()
    digest = hashlib.sha256(raw).hexdigest()
    if len(raw) != SDL3_SIZE or digest != SDL3_SHA256:
        sys.exit("stage_prebuilt: %s is not the pinned SDL3 zip (%s); refusing.\n  size %d, sha256 %s\n  want %d, %s"
                 % (zip_path, SDL3_URL, len(raw), digest, SDL3_SIZE, SDL3_SHA256))
    with zipfile.ZipFile(zip_path) as z:
        place(z.read("SDL3.dll"), os.path.join(root, SDL3_DLL), SDL3_DLL)


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--tools", required=True, help="the tools release folder")
    ap.add_argument("--sdl3", help="libsdl's SDL3 release zip (SDL3_URL), checked against the pin")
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
