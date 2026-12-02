"""Archipelia: build ootrr.apworld and its builds manifest ootrr.apworld.json from the pinned OOTRR source.

    py -3 -I tools/archipelia/build_apworld.py --src <OOTRR checkout> --commit 7de5a22 --ootrr <ootrr.exe> --out <folder>

Takes archipelago/ootrr and tools/build_apworld.py of the commit out of the checkout with `git archive` into a temporary folder
outside the repo, runs OOTRR's own build_apworld.py with the pinned ootrr.exe (it exports the logic bundles first), and writes
into --out: ootrr.apworld, and ootrr.apworld.json, the builds manifest gpu/vk/archipelia/lobby/lobby_worldproof.cpp reads
(game, module, worldVersion, minimumAp, builds[{archipelagoVersion, file, sha256, size}]). One build per Archipelago version in
ARCHIPELAGO_VERSIONS below (the versions it is tested on), each the same apworld: the world has no per-version code, its
minimum_ap_version (minimumAp, the floor) only has to be at or below each. The client joins any engine at or above the
floor and sends the newest build not newer than the engine (lobby/lobby_versions.h). No Sigstore
bundle is written: a local build is unsigned, so the world joins as unlisted. Safe to run again: the files are replaced.

With --app-version <v> (the release workflow, .github/workflows/release.yml) the builds are for signing, like SoH's build-apworld.mjs: the
manifest gets appVersion, each build's file is the kit's name ootrr-ap<archipelagoVersion>.apworld (a copy of ootrr.apworld) and
its bundle <file>.sigstore.json (the workflow saves the attestation under it), and archipelia.json, the client kit's release
entry, is written next to them. The local path without the option is unchanged.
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
KIT_VERSION = "0.3.0"
RELEASE_FORMAT = 1
RELEASE_ENTRY = "archipelia.json"
MAX_RELEASE_ENTRY_BYTES = 64 * 1024
AP_VERSION = re.compile(r"^\d+\.\d+\.\d+$")
# The Archipelago versions the world is tested on, oldest first: information, never a cap (the world's own minimum_ap_version
# is the floor, the manifest's minimumAp). The one place for them; the game reads the manifest.
ARCHIPELAGO_VERSIONS = ("0.6.7", "0.6.8")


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


def version_key(version):
    return tuple(int(n) for n in version.split("."))


def builds_manifest(apworld, app_version=None):
    """The manifest dict for the apworld file: one build per ARCHIPELAGO_VERSIONS entry, all of the same bytes.
    With app_version a build is named by the kit's rule and carries its bundle name; without, file ootrr.apworld, no bundle."""
    with open(apworld, "rb") as f:
        data = f.read()
    m = read_world_manifest(apworld)
    for version in ARCHIPELAGO_VERSIONS:
        if version_key(version) < version_key(m["minimum_ap_version"]):
            sys.exit("build_apworld: the world needs Archipelago %s or newer, so it has no build for %s."
                     % (m["minimum_ap_version"], version))
    manifest = {"game": m["game"], "module": MODULE, "worldVersion": m["world_version"]}
    if app_version:
        manifest["appVersion"] = app_version
    manifest["minimumAp"] = m["minimum_ap_version"]
    manifest["builds"] = []
    for version in ARCHIPELAGO_VERSIONS:
        build = {
            "archipelagoVersion": version,
            "file": APWORLD,
            "sha256": hashlib.sha256(data).hexdigest(),
            "size": len(data),
        }
        if app_version:
            build["file"] = "%s-ap%s.apworld" % (MODULE, version)
            build["bundle"] = build["file"] + ".sigstore.json"
        manifest["builds"].append(build)
    return manifest


def release_entry(manifest):
    """archipelia.json, the client kit's release entry (kit key order, direct world, default player file)."""
    entry = {
        "format": RELEASE_FORMAT,
        "game": manifest["game"],
        "module": manifest["module"],
        "worldVersion": manifest["worldVersion"],
        "minimumAp": manifest["minimumAp"],
        "direct": True,
        "kit": KIT_VERSION,
        "appVersion": manifest["appVersion"],
        "builds": manifest["builds"],
    }
    text = json.dumps(entry, indent=2) + "\n"
    if len(text.encode("utf-8")) > MAX_RELEASE_ENTRY_BYTES:
        sys.exit("build_apworld: %s is above %d bytes." % (RELEASE_ENTRY, MAX_RELEASE_ENTRY_BYTES))
    return text


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--src", required=True, help="OOTRR git checkout (e.g. X:/kaeporalia-refs/ootrando-ootrr)")
    ap.add_argument("--commit", required=True, help="pinned commit or tag (docs/archipelia/ootrr-pin.md)")
    ap.add_argument("--ootrr", required=True, help="the pinned ootrr.exe")
    ap.add_argument("--out", required=True, help="folder for ootrr.apworld and ootrr.apworld.json")
    ap.add_argument("--app-version", help="release build for signing: the tag without its v; adds bundle names, the per-build "
                    "file and archipelia.json")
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
        manifest = builds_manifest(built, a.app_version)
        shutil.copyfile(built, os.path.join(out, APWORLD))
        if a.app_version:
            for b in manifest["builds"]:
                shutil.copyfile(built, os.path.join(out, b["file"]))
            with open(os.path.join(out, RELEASE_ENTRY), "w", encoding="utf-8", newline="\n") as f:
                f.write(release_entry(manifest))
        with open(os.path.join(out, APWORLD + ".json"), "w", encoding="utf-8", newline="\n") as f:
            f.write(json.dumps(manifest, indent=2) + "\n")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    for b in manifest["builds"]:
        print("wrote %s (sha256 %s, %d bytes) for Archipelago %s, %s"
              % (os.path.join(out, b["file"]), b["sha256"], b["size"], b["archipelagoVersion"],
                 "to be signed as " + b["bundle"] if a.app_version else "unsigned"))


if __name__ == "__main__":
    main()
