"""Archipelia: stage the prebuilt runtime DLLs a git checkout lacks (.gitignore leaves out *.dll).

    py -3 -I tools/archipelia/stage_prebuilt.py --tools <tools release folder> [--root <source root>]

Copies SDL2.dll and SDL3.dll (third_party/sdl2) and renhdrum.dll (third_party/renhdrum) from the tools release into the same
paths under the source root (default: the repo root), where nx2/build.py looks for them. A file missing from the tools
release is skipped. Refuses when the release's third_party/sdl2/VERSION.txt differs from the checkout's. Safe to run again:
a file already identical is left alone. To build renhdrum.dll from source instead, use scripts/renhdrum.py.
"""
import argparse
import filecmp
import os
import shutil
import sys

FILES = (
    "third_party/sdl2/SDL2.dll",
    "third_party/sdl2/SDL3.dll",
    "third_party/renhdrum/renhdrum.dll",
)
VERSION = "third_party/sdl2/VERSION.txt"


def read_version(path):
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        return f.read().replace("\r\n", "\n").strip()


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--tools", required=True, help="the tools release folder")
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


if __name__ == "__main__":
    main()
