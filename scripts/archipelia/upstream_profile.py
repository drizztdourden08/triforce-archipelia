#!/usr/bin/env python3
"""Fetch upstream's published play profile into <work>.

Downloads one pinned upstream Triforce-Tools-code.zip, checks its size and
SHA-256, and extracts only the profile and pipeline-state files under
tools/work/ (lists, LLVM profiles, a pipeline cache; no game data).
Every other path in the zip is skipped. Re-pin on each upstream merge
(docs/REBASE.md).

  python -I scripts/archipelia/upstream_profile.py <work> [--zip <local.zip>]
"""
import argparse
import hashlib
import os
import sys
import urllib.request
import zipfile

VERSION = "v0.9.1"
URL = ("https://git.triforceproject.com/triforce/downloads/releases/download/"
       "v0.9.1/Triforce-Tools-code.zip")
SIZE = 17142905
SHA256 = "ea066c2f0f7cc6aca6ce60063134656c4de170fceb8ba463e743997b8afb4479"
# (dl.triforceproject.com sits behind Cloudflare, which refuses urllib's default "Python-urllib" agent with a 403;
# the script names itself instead)
USER_AGENT = "triforce-archipelia-ci (+https://github.com/drizztdourden08/triforce-archipelia)"

PREFIX = "tools/work/"
FILES = frozenset(PREFIX + n for n in (
    "hot_funcs.txt", "hot_order.txt", "hookshot_pieces.prof",
    "triforce_vk.profdata", "pipeline_states.bin"))
IMAGE_PREFIX = PREFIX + "image/"


def wanted(name):
    """True for a path we extract; False for everything else."""
    if name in FILES:
        return True
    if name.startswith(IMAGE_PREFIX):
        rel = name[len(IMAGE_PREFIX):]
        return bool(rel) and "/" not in rel
    return False


def safe(name):
    return ("\\" not in name and ".." not in name.split("/")
            and not name.startswith("/") and ":" not in name)


def sha256_of(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def download(dest):
    req = urllib.request.Request(URL, headers={"User-Agent": USER_AGENT})
    with urllib.request.urlopen(req, timeout=120) as r, open(dest, "wb") as f:
        while True:
            block = r.read(1 << 20)
            if not block:
                break
            f.write(block)


def check(path):
    size = os.path.getsize(path)
    if size != SIZE:
        sys.exit(f"upstream profile zip: size {size}, want {SIZE}")
    if sha256_of(path) != SHA256:
        sys.exit("upstream profile zip: SHA-256 mismatch")


def extract(path, work):
    work = os.path.abspath(work)
    done = 0
    with zipfile.ZipFile(path) as z:
        for info in z.infolist():
            name = info.filename
            if not name.startswith(PREFIX) or name.endswith("/"):
                continue
            if not safe(name) or not wanted(name):
                continue
            out = os.path.abspath(os.path.join(work, name[len(PREFIX):]))
            if os.path.commonpath([work, out]) != work:
                sys.exit(f"refusing path outside work: {name}")
            os.makedirs(os.path.dirname(out), exist_ok=True)
            with z.open(info) as src, open(out, "wb") as dst:
                dst.write(src.read())
            done += 1
    missing = [n for n in FILES if not os.path.isfile(
        os.path.join(work, n[len(PREFIX):]))]
    if missing:
        sys.exit("upstream profile zip lacks: " + ", ".join(sorted(missing)))
    return done


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("work", help="folder that receives hot_funcs.txt, image/, ...")
    ap.add_argument("--zip", help="use this local copy instead of downloading")
    args = ap.parse_args()
    path = args.zip
    tmp = None
    if not path:
        os.makedirs(args.work, exist_ok=True)
        tmp = os.path.join(os.path.abspath(args.work), ".upstream-code.zip")
        download(tmp)
        path = tmp
    try:
        check(path)
        n = extract(path, args.work)
    finally:
        if tmp and os.path.exists(tmp):
            os.remove(tmp)
    print(f"upstream play profile {VERSION}: {n} files into {args.work}")


if __name__ == "__main__":
    main()
