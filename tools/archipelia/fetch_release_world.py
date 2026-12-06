"""(Archipelia) Fetch a release tag's signed lobby world into third_party/archipelia-apworld for local builds.

    py -3 -I tools/archipelia/fetch_release_world.py --tag v0.5.2 [--repo drizztdourden08/triforce-archipelia] [--out third_party/archipelia-apworld]

Downloads from https://github.com/<repo>/releases/download/<tag>/<name>: ootrr.apworld.json first, then every `file` and
`bundle` it names, plus ootrr.apworld and ootrr.apworld.sigstore.json. Each build's file is checked against the manifest's
size and sha256; any mismatch refuses and writes nothing. Files go to a temp folder first, then replace the out folder's
world files; old ootrr*.apworld* files the new manifest no longer names are removed, nothing else is touched.
These are our own code assets (the Python randomizer world and its attestations), never game data.
docs/archipelia/apworld.md.
"""
import argparse
import fnmatch
import hashlib
import json
import os
import shutil
import sys
import tempfile
import urllib.error
import urllib.parse
import urllib.request

APWORLD = "ootrr.apworld"
MANIFEST = APWORLD + ".json"
PATTERN = "ootrr*.apworld*"


def download(repo, tag, name):
    url = "https://github.com/%s/releases/download/%s/%s" % (repo, urllib.parse.quote(tag), urllib.parse.quote(name))
    try:
        with urllib.request.urlopen(url, timeout=120) as r:
            return r.read()
    except urllib.error.URLError as e:
        sys.exit("refused: cannot download %s (%s)" % (url, e))


def plain(name):
    return isinstance(name, str) and name not in ("", ".", "..") and os.path.basename(name) == name and "\\" not in name


def builds_of(manifest):
    builds = manifest.get("builds", [])
    return [b for b in builds if isinstance(b, dict)] if isinstance(builds, list) else []


def wanted_names(manifest):
    names = [APWORLD, APWORLD + ".sigstore.json"]
    for b in builds_of(manifest):
        for k in ("file", "bundle"):
            if b.get(k) is not None:
                if not plain(b[k]):
                    sys.exit("refused: manifest names a path, not a file: %r" % (b[k],))
                names.append(b[k])
    return list(dict.fromkeys(names))


def check_builds(manifest, blobs):
    for b in builds_of(manifest):
        if "file" not in b:
            continue
        data = blobs[b["file"]]
        if "size" in b and b["size"] != len(data):
            sys.exit("refused: %s size %d, manifest says %s" % (b["file"], len(data), b["size"]))
        digest = hashlib.sha256(data).hexdigest()
        if "sha256" in b and str(b["sha256"]).lower() != digest:
            sys.exit("refused: %s sha256 %s, manifest says %s" % (b["file"], digest, b["sha256"]))


def install(out, blobs):
    os.makedirs(out, exist_ok=True)
    stage = tempfile.mkdtemp(prefix=".fetch-world-", dir=out)
    try:
        for name, data in blobs.items():
            with open(os.path.join(stage, name), "wb") as f:
                f.write(data)
        for old in sorted(os.listdir(out)):
            if fnmatch.fnmatch(old, PATTERN) and old not in blobs and os.path.isfile(os.path.join(out, old)):
                os.remove(os.path.join(out, old))
                print("removed: " + old)
        for name, data in blobs.items():
            os.replace(os.path.join(stage, name), os.path.join(out, name))
            print("wrote: %s (%d bytes)" % (name, len(data)))
    finally:
        shutil.rmtree(stage, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser(description="Fetch a release tag's signed lobby world.")
    ap.add_argument("--tag", required=True, help="release tag, e.g. v0.5.2")
    ap.add_argument("--repo", default="drizztdourden08/triforce-archipelia")
    ap.add_argument("--out", default="third_party/archipelia-apworld")
    a = ap.parse_args()
    raw = download(a.repo, a.tag, MANIFEST)
    try:
        manifest = json.loads(raw.decode("utf-8"))
    except ValueError:
        sys.exit("refused: %s is not valid JSON" % MANIFEST)
    if not isinstance(manifest, dict):
        sys.exit("refused: %s is not an object" % MANIFEST)
    blobs = {MANIFEST: raw}
    for name in wanted_names(manifest):
        blobs[name] = download(a.repo, a.tag, name)
    check_builds(manifest, blobs)
    install(a.out, blobs)
    print("done: %d files from %s %s into %s" % (len(blobs), a.repo, a.tag, a.out))


if __name__ == "__main__":
    main()
