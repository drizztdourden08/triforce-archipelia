"""Archipelia: build ootrr.apworld and its builds manifest ootrr.apworld.json from the pinned OOTRR source.

    py -3 -I tools/archipelia/build_apworld.py --src <OOTRR checkout> --commit 7de5a22 --ootrr <ootrr.exe> --out <folder>

Takes archipelago/ootrr and tools/build_apworld.py of the commit out of the checkout with `git archive` into a temporary folder
outside the repo, runs OOTRR's own build_apworld.py with the pinned ootrr.exe (it exports the logic bundles first), and writes
into --out: ootrr.apworld, and ootrr.apworld.json, the builds manifest gpu/vk/archipelia/lobby/lobby_worldproof.cpp reads
(game, module, worldVersion, minimumAp, builds[{archipelagoVersion, file, sha256, size}]). One build, for the apworld's own
minimum_ap_version (the Archipelago version the lobby client runs, kArchipelagoVersion in lobby_port.cpp). No Sigstore bundle
is written: a local build is unsigned, so the world joins as unlisted. Safe to run again: the files are replaced.
The pin: docs/archipelia/ootrr-pin.md. How to stage the result for the build: docs/archipelia/apworld.md.
"""
import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import zipfile

APWORLD = "ootrr.apworld"
MODULE = "ootrr"
AP_VERSION = re.compile(r"^\d+\.\d+\.\d+$")


def run(cmd):
    r = subprocess.run(cmd)
    if r.returncode:
        sys.exit("build_apworld: failed (%d): %s" % (r.returncode, " ".join(str(c) for c in cmd)))


def extract_source(src, commit, dest):
    """archipelago/ootrr and tools/build_apworld.py of the commit, unpacked under dest/tree."""
    tar = os.path.join(dest, "src.tar")
    run(["git", "-C", src, "archive", commit, "archipelago/ootrr", "tools/build_apworld.py", "-o", tar])
    tree = os.path.join(dest, "tree")
    os.makedirs(tree)
    with tarfile.open(tar) as t:
        t.extractall(tree, filter="data")
    return tree


def read_world_manifest(apworld):
    with zipfile.ZipFile(apworld) as z:
        m = json.loads(z.read(MODULE + "/archipelago.json").decode("utf-8"))
    for key in ("game", "world_version", "minimum_ap_version"):
        if not isinstance(m.get(key), str) or not m[key]:
            sys.exit("build_apworld: archipelago.json has no %s." % key)
    if not AP_VERSION.match(m["minimum_ap_version"]):
        sys.exit("build_apworld: minimum_ap_version %r is not X.Y.Z." % m["minimum_ap_version"])
    return m


def builds_manifest(apworld):
    """The manifest dict for the apworld file: one build, for its own minimum Archipelago version, no bundle."""
    with open(apworld, "rb") as f:
        data = f.read()
    m = read_world_manifest(apworld)
    return {
        "game": m["game"],
        "module": MODULE,
        "worldVersion": m["world_version"],
        "minimumAp": m["minimum_ap_version"],
        "builds": [{
            "archipelagoVersion": m["minimum_ap_version"],
            "file": APWORLD,
            "sha256": hashlib.sha256(data).hexdigest(),
            "size": len(data),
        }],
    }


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--src", required=True, help="OOTRR git checkout (e.g. X:/kaeporalia-refs/ootrando-ootrr)")
    ap.add_argument("--commit", required=True, help="pinned commit or tag (docs/archipelia/ootrr-pin.md)")
    ap.add_argument("--ootrr", required=True, help="the pinned ootrr.exe")
    ap.add_argument("--out", required=True, help="folder for ootrr.apworld and ootrr.apworld.json")
    a = ap.parse_args()
    if not os.path.isfile(a.ootrr):
        sys.exit("build_apworld: no ootrr executable at %s." % a.ootrr)
    out = os.path.abspath(a.out)
    os.makedirs(out, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix="ootrr-apworld-")
    try:
        tree = extract_source(a.src, a.commit, tmp)
        built = os.path.join(tmp, APWORLD)
        run([sys.executable, "-I", os.path.join(tree, "tools", "build_apworld.py"), "--ootrr", os.path.abspath(a.ootrr),
             "--out", built])
        manifest = builds_manifest(built)
        shutil.copyfile(built, os.path.join(out, APWORLD))
        with open(os.path.join(out, APWORLD + ".json"), "w", encoding="utf-8", newline="\n") as f:
            f.write(json.dumps(manifest, indent=2) + "\n")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    b = manifest["builds"][0]
    print("wrote %s (sha256 %s, %d bytes) for Archipelago %s, unsigned"
          % (os.path.join(out, APWORLD), b["sha256"], b["size"], b["archipelagoVersion"]))


if __name__ == "__main__":
    main()
