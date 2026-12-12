"""The Tracker's proven places (gpu/vk/archipelia/tracker/trk_proven.cpp, no ImGui, no game): a made check the logic could not
reach enters its region at the one age that can have made it, and what is beyond is judged from there.

    python -I -B tests/test_trk_proven.py [--cxx clang++]
"""
import argparse
import os
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
AP = ROOT / "gpu" / "vk" / "archipelia"
SOURCES = ["trk_proven.cpp", "trk_search.cpp", "trk_world.cpp", "trk_rule.cpp", "trk_value.cpp"]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cxx", default="clang++")
    cxx = ap.parse_args().cxx
    json_dir = os.environ.get("NLOHMANN_INCLUDE_DIR") or str(ROOT / "third_party" / "nlohmann" / "include")
    if not (Path(json_dir) / "nlohmann" / "json.hpp").is_file():
        print("skipped: no folder holding nlohmann/json.hpp (NLOHMANN_INCLUDE_DIR, or third_party/nlohmann/include)")
        return 0
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "trk_proven_test.exe"
        subprocess.run([cxx, "-std=c++20", "-Wall", "-Werror", "-I", str(AP), "-I", json_dir,
                        str(ROOT / "tests" / "archipelia" / "trk_proven_test.cpp"), *(str(AP / "tracker" / s) for s in SOURCES),
                        *(["-static"] if os.name == "nt" else []), "-o", str(exe)], check=True)
        return subprocess.run([str(exe)]).returncode


if __name__ == "__main__":
    raise SystemExit(main())
