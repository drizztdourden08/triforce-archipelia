"""Store of compiled Windows deps in the `windows-parts` GitHub release (not "latest").

key <part>              the part's recipe hash (12 hex): sha256 of scripts/windows/build_<part>.sh, scripts/windows/pins.py
                        (when present) and the llvm-mingw pin line of scripts/make_setup_parts.py.
get <part> <key> <dest> download TriforceWin-<part>-<key>.zip into <dest>, checked against its .sha256 sidecar.
put <dir>               upload every TriforceWin-*.zip with its .sha256 sidecar; a name already there is left.
Needs GH_TOKEN and GITHUB_REPOSITORY (put also GITHUB_SHA when it has to create the release).
"""
import hashlib
import json
import os
import sys
import urllib.error
import urllib.request

TAG = "windows-parts"
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))


def api(path, data=None, ctype="application/json", method=None, url=None):
    url = url or "https://api.github.com/repos/%s/%s" % (os.environ["GITHUB_REPOSITORY"], path)
    if data is not None and ctype == "application/json":
        data = json.dumps(data).encode()
    req = urllib.request.Request(url, data=data, method=method)
    req.add_header("Authorization", "Bearer " + os.environ["GH_TOKEN"])
    req.add_header("Accept", "application/vnd.github+json")
    req.add_header("User-Agent", "Triforce-Archipelia")
    if data is not None:
        req.add_header("Content-Type", ctype)
    return urllib.request.urlopen(req, timeout=600)


def recipe_key(part):
    h = hashlib.sha256()
    win = os.path.join(ROOT, "scripts", "windows")
    for path in (os.path.join(win, "build_%s.sh" % part), os.path.join(win, "pins.py")):
        if os.path.isfile(path):
            h.update(os.path.basename(path).encode() + b"\0" + open(path, "rb").read())
        elif path.endswith(".sh"):
            sys.exit("no recipe: " + path)
    for line in open(os.path.join(ROOT, "scripts", "make_setup_parts.py"), encoding="utf-8"):
        if line.startswith("LLVM = "):
            h.update(line.encode())
    return h.hexdigest()[:12]


def release(create):
    try:
        return json.load(api("releases/tags/" + TAG))
    except urllib.error.HTTPError as e:
        if e.code != 404 or not create:
            raise
    body = {"tag_name": TAG, "target_commitish": os.environ["GITHUB_SHA"], "name": "Windows builder parts",
            "body": "Compiled deps the Windows release build reuses. A file's name carries its recipe key; "
                    "a part that did not change is not uploaded again. This release is not a version of the game.",
            "prerelease": True, "make_latest": "false"}
    return json.load(api("releases", body, method="POST"))


def sha256_of(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def download(asset, dest):
    req = urllib.request.Request(asset["url"])  # the asset's API url; octet-stream gives the bytes
    req.add_header("Authorization", "Bearer " + os.environ["GH_TOKEN"])
    req.add_header("Accept", "application/octet-stream")
    req.add_header("User-Agent", "Triforce-Archipelia")
    with urllib.request.urlopen(req, timeout=600) as r, open(dest, "wb") as f:
        while chunk := r.read(1 << 20):
            f.write(chunk)


def cmd_get(part, key, dest):
    name = "TriforceWin-%s-%s.zip" % (part, key)
    assets = {a["name"]: a for a in release(False).get("assets", [])}
    if name not in assets or name + ".sha256" not in assets:
        sys.exit("missing on %s: %s" % (TAG, name))
    os.makedirs(dest, exist_ok=True)
    zpath, spath = os.path.join(dest, name), os.path.join(dest, name + ".sha256")
    download(assets[name], zpath)
    download(assets[name + ".sha256"], spath)
    if sha256_of(zpath) != open(spath).read().split()[0].lower():
        os.remove(zpath)
        sys.exit("checksum mismatch: " + name)
    print("got", zpath)


def cmd_put(folder):
    if not os.path.isdir(folder):   # (every part came from windows-parts: the job built none, so no folder was uploaded)
        print("no new parts to put")
        return
    rel = release(True)
    have = {a["name"] for a in rel.get("assets", [])}
    upload = rel["upload_url"].split("{")[0]
    for name in sorted(os.listdir(folder)):
        if not (name.startswith("TriforceWin-") and name.endswith(".zip")):
            continue
        path = os.path.join(folder, name)
        with open(path + ".sha256", "w") as f:
            f.write("%s  %s\n" % (sha256_of(path), name))
        for asset, ctype in ((name, "application/zip"), (name + ".sha256", "text/plain")):
            if asset in have:
                print("already on %s: %s" % (TAG, asset))
                continue
            print("uploading", asset)
            with open(os.path.join(folder, asset), "rb") as f:
                api(None, f.read(), ctype, "POST", "%s?name=%s" % (upload, asset))
    print("parts published")


def main(argv):
    if len(argv) == 2 and argv[0] == "key":
        print(recipe_key(argv[1]))
    elif len(argv) == 4 and argv[0] == "get":
        cmd_get(*argv[1:])
    elif len(argv) == 2 and argv[0] == "put":
        cmd_put(argv[1])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
