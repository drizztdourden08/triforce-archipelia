"""(Archipelia) The lobby world's files in a folder: ootrr.apworld, its builds manifest ootrr.apworld.json, and every file
and Sigstore bundle the manifest names (a signed release build: ootrr-ap<version>.apworld and its .sigstore.json).
build.py and make_game.py stage exactly these into the game's archipelia/ folder. docs/archipelia/apworld.md."""
import json
import os

APWORLD = "ootrr.apworld"
MANIFEST = APWORLD + ".json"


def world_files(folder):
    """The world's file names present in folder, the manifest's builds included; [] when there is no ootrr.apworld."""
    if not os.path.isfile(os.path.join(folder, APWORLD)):
        return []
    names = [APWORLD, MANIFEST, APWORLD + ".sigstore.json"]
    try:
        with open(os.path.join(folder, MANIFEST), encoding="utf-8") as f:
            builds = json.load(f).get("builds", [])
    except (OSError, ValueError):
        builds = []
    for b in builds if isinstance(builds, list) else []:
        names += [b.get(k) for k in ("file", "bundle") if isinstance(b, dict) and isinstance(b.get(k), str)]
    seen = []
    for n in names:   # a manifest names plain files only, never a path
        if n not in seen and os.path.basename(n) == n and os.path.isfile(os.path.join(folder, n)):
            seen.append(n)
    return seen
