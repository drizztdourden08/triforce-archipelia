"""Archipelia: the builds manifest tools/archipelia/build_apworld.py writes (builds_manifest), on a small fake apworld.

The world's Archipelago version is a minimum: the manifest has minimumAp, no maximumAp, and one build per tested version
(0.6.7 and 0.6.8), all of the same bytes. Local: file ootrr.apworld, no bundle. Release (--app-version): file
ootrr-ap<version>.apworld and bundle <file>.sigstore.json. A tested version below the world's minimum is refused.

    python -I -B tests/test_archipelia_apworld.py
"""
import importlib.util
import json
import os
from pathlib import Path
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
FAILS = []


def check(ok, what):
    if not ok:
        FAILS.append(what)
        print("FAIL: " + what)


def load_builder():
    spec = importlib.util.spec_from_file_location("build_apworld", ROOT / "tools" / "archipelia" / "build_apworld.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def fake_apworld(folder, minimum):
    path = os.path.join(folder, "ootrr.apworld")
    with zipfile.ZipFile(path, "w") as z:
        z.writestr("ootrr/archipelago.json", json.dumps(
            {"game": "OOTRR", "world_version": "0.4.0", "minimum_ap_version": minimum}))
    return path


def main():
    b = load_builder()
    check(tuple(b.ARCHIPELAGO_VERSIONS) == ("0.6.7", "0.6.8"), "tested versions are 0.6.7 and 0.6.8")
    with tempfile.TemporaryDirectory() as tmp:
        local = b.builds_manifest(fake_apworld(tmp, "0.6.7"))
        check(local["minimumAp"] == "0.6.7" and "maximumAp" not in local, "minimumAp is the floor, no maximumAp")
        check([x["archipelagoVersion"] for x in local["builds"]] == ["0.6.7", "0.6.8"], "a build per tested version")
        check(all(x["file"] == "ootrr.apworld" and "bundle" not in x for x in local["builds"]), "local: one file, no bundle")
        check(len({x["sha256"] for x in local["builds"]}) == 1, "every build has the bytes of the same apworld")
        signed = b.builds_manifest(fake_apworld(tmp, "0.6.7"), "1.2.3")
        check(signed["appVersion"] == "1.2.3", "release: appVersion")
        check([x["file"] for x in signed["builds"]] == ["ootrr-ap0.6.7.apworld", "ootrr-ap0.6.8.apworld"], "release: per-version files")
        check([x["bundle"] for x in signed["builds"]] ==
              ["ootrr-ap0.6.7.apworld.sigstore.json", "ootrr-ap0.6.8.apworld.sigstore.json"], "release: per-version bundles")
        check(len(b.release_entry(signed)) > 0 and json.loads(b.release_entry(signed))["builds"] == signed["builds"],
              "archipelia.json carries the builds")
        try:
            b.builds_manifest(fake_apworld(tmp, "0.6.8"))
            check(False, "a world needing 0.6.8 was given a 0.6.7 build")
        except SystemExit:
            pass
    print("test_archipelia_apworld: %s" % ("ok" if not FAILS else "%d failed" % len(FAILS)))
    return 1 if FAILS else 0


if __name__ == "__main__":
    raise SystemExit(main())
