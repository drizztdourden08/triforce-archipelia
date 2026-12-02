"""Download the pinned parts of the Windows release build (scripts/windows/pins.py), size and SHA-256 checked.

    python -I scripts/windows/fetch_deps.py <dest> [part ...] [--cache DIR]
    python -I scripts/windows/fetch_deps.py --list

No part names means every downloadable part (the "git" parts are fetched by assemble_deps.py). Each file lands in <dest> under its download name. A download is kept in the cache
(--cache, else $RUNNER_TEMP/triforce-win-deps, else the system temp folder) and used again while its size and hash
match. Retries come from scripts/release_parts.get. A mismatch stops with an error; nothing is unpacked here.
"""
import argparse
import hashlib
import importlib.util
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


pins = load("win_pins", os.path.join(HERE, "pins.py"))
release_parts = load("release_parts", os.path.join(os.path.dirname(HERE), "release_parts.py"))


def cached(cache, name):
    """The part's verified file in the cache, downloaded when it is missing or different"""
    p = pins.PARTS[name]
    path = os.path.join(cache, "%s-%s" % (p["sha256"][:12], p["url"].rsplit("/", 1)[-1]))
    if os.path.isfile(path) and os.path.getsize(path) == p["size"] and release_parts.sha256(path) == p["sha256"]:
        return path
    print("downloading %s (%.1f MB)" % (p["url"], p["size"] / 1e6), file=sys.stderr, flush=True)
    data = release_parts.get(p["url"])
    if len(data) != p["size"] or hashlib.sha256(data).hexdigest() != p["sha256"]:
        sys.exit("%s: %s is not the pinned size and SHA-256 (%d bytes)" % (name, p["url"], len(data)))
    with open(path + ".new", "wb") as f:
        f.write(data)
    os.replace(path + ".new", path)
    return path


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dest", nargs="?")
    ap.add_argument("parts", nargs="*")
    ap.add_argument("--cache")
    ap.add_argument("--list", action="store_true", help="print the part names and exit")
    a = ap.parse_args()
    if a.list:
        print("\n".join(pins.PARTS))
        return 0
    if not a.dest:
        ap.error("a destination folder is needed")
    files = [n for n, p in pins.PARTS.items() if p["kind"] != "git"]
    git = [n for n in a.parts if n in pins.PARTS and pins.PARTS[n]["kind"] == "git"]
    if git:
        sys.exit("%s: a git part, fetched by assemble_deps.py" % ", ".join(git))
    unknown = [n for n in a.parts if n not in pins.PARTS]
    if unknown:
        sys.exit("unknown part(s): %s (known: %s)" % (", ".join(unknown), ", ".join(pins.PARTS)))
    cache = a.cache or os.path.join(os.environ.get("RUNNER_TEMP") or tempfile.gettempdir(), "triforce-win-deps")
    os.makedirs(cache, exist_ok=True)
    os.makedirs(a.dest, exist_ok=True)
    for name in a.parts or files:
        out = os.path.join(a.dest, pins.PARTS[name]["url"].rsplit("/", 1)[-1])
        shutil.copyfile(cached(cache, name), out)
        print("%s -> %s" % (name, out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
