"""Archipelia Randomizer page model (gpu/vk/archipelia/rando): the pure parts, against tests/archipelia/fixtures/settings-dump.json.

tests/archipelia/rando_test.cpp is compiled from the rando files (schema, menu, values, store, codec) and the few helpers they
use (ap_settings, ap_proc) and run on the fixture: parse, defaults, clean, dependency states, presets, adopt, the store round trip,
the codec's pure parts. It never runs ootrr.exe.

Takes the nlohmann header from the repo unless told otherwise (it says in one line when it lacks it, exit 0):
  NLOHMANN_INCLUDE_DIR      the folder that holds nlohmann/json.hpp (default: third_party/nlohmann/include)

    python -I -B tests/test_archipelia_rando.py [--cxx g++]
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
ARCH = ROOT / "gpu" / "vk" / "archipelia"
# Windows: link the C++ runtime in, so the test exe loads without the compiler's DLLs beside it.
STATIC = ["-static"] if os.name == "nt" else []
FIXTURE = ROOT / "tests" / "archipelia" / "fixtures" / "settings-dump.json"

SOURCES = [
    "rando/rando_schema.cpp", "rando/rando_menu.cpp", "rando/rando_values.cpp", "rando/rando_store.cpp", "rando/rando_codec.cpp",
    "ap_settings.cpp", "ap_proc.cpp", "ap_run.cpp",
]


def check(cond, what):
    if not cond:
        raise SystemExit("FAIL: " + what)


def run(command):
    flags = (subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS) if os.name == "nt" else 0
    result = subprocess.run(command, creationflags=flags, capture_output=True, text=True, encoding="utf-8", errors="replace")
    shown = " ".join(str(c) for c in command[:1] + command[-2:])
    check(result.returncode == 0, "%s (exit %#x):\n%s%s" % (shown, result.returncode & 0xFFFFFFFF, result.stdout, result.stderr))
    return result.stdout


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    json_dir = os.environ.get("NLOHMANN_INCLUDE_DIR") or str(ROOT / "third_party" / "nlohmann" / "include")
    if not (Path(json_dir) / "nlohmann" / "json.hpp").is_file():
        print("skipped: no folder holding nlohmann/json.hpp (NLOHMANN_INCLUDE_DIR, or third_party/nlohmann/include)")
        return
    check(FIXTURE.is_file(), "missing fixture " + str(FIXTURE))
    missing = [s for s in SOURCES if not (ARCH / s).is_file()]
    check(not missing, "missing sources: " + ", ".join(missing))
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / ("rando_test.exe" if os.name == "nt" else "rando_test")
        run([args.cxx, "-std=c++20", "-O0", "-Wall", "-I", json_dir, str(ROOT / "tests" / "archipelia" / "rando_test.cpp")] +
            [str(ARCH / s) for s in SOURCES] + STATIC + ["-o", str(exe)])
        work = Path(tmp) / "work"
        work.mkdir()
        out = run([str(exe), str(FIXTURE), str(work)])
        check("rando_test: ok" in out, "rando_test did not say ok:\n" + out)
    print("test_archipelia_rando: ok")


if __name__ == "__main__":
    main()
