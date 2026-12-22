"""Archipelia client core (gpu/vk/archipelia/ap_records, ap_slotdata, ap_bridge, ap_settings, ap_errors, ap_hints, ap_build,
net/sha256, net/base64; no game, no network).

tests/archipelia/client_test.cpp is built with g++ and run on vectors this driver computes with hashlib and base64 at run
time: sha256 of byte strings of many lengths (the padding edges), base64 round trips, and record keys (first 12 hex of the
sha256 of the parts joined by NUL, as OOTRR's client.py). The test then covers received_entries (-2, -1 and overflow),
the slot_data drop rules and the `detect` refusal, the bridge from scripted events to the exact down lines, settings
(the password is never written), error texts, the build arguments and the hint rows.

Needs third_party/nlohmann (P4) and host/archipelia/ap_wire.h (P1); with either missing the test says so and passes
nothing (exit 0, "SKIP"), so run_all stays usable before the packages merge.

    python -I -B tests/test_archipelia_client.py [--cc gcc] [--cxx g++]
"""
import argparse
import base64
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

RUN_ALL_ARGS = ["--cc", "gcc", "--cxx", "g++"]

ROOT = Path(__file__).resolve().parents[1]
AP = ROOT / "gpu" / "vk" / "archipelia"
# Windows: link the C++ runtime in, so the test exe loads without the compiler's DLLs beside it.
STATIC = ["-static"] if os.name == "nt" else []

SOURCES = ["ap_records.cpp", "ap_slotdata.cpp", "ap_bridge.cpp", "ap_bridge_owed.cpp", "ap_detect_extra.cpp", "ap_settings.cpp", "ap_errors.cpp", "ap_hints.cpp",
           "ap_build.cpp", "ap_proc.cpp", "ap_run.cpp", "ap_start_checks.cpp", "ap_seed_settings.cpp", "lobby/lobby_zip.cpp", "lobby/lobby_inflate.cpp", "net/sha256.cpp", "net/base64.cpp"]


def check(cond, what):
    if not cond:
        raise SystemExit("FAIL: " + what)


def run(command, says=None, **more):
    flags = (subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS) if os.name == "nt" else 0
    result = subprocess.run(command, creationflags=flags, capture_output=True, text=True, encoding="utf-8", errors="replace", **more)
    check(result.returncode == 0 and (says is None or says in result.stdout),
          "%s (exit %#x):\n%s%s" % (" ".join(str(c) for c in command[:1] + command[-2:]), result.returncode & 0xFFFFFFFF,
                                     result.stdout, result.stderr))
    return result.stdout


def vectors():
    lines = []
    for n in (0, 1, 3, 55, 56, 57, 63, 64, 65, 119, 120, 121, 200, 1000):
        data = bytes((i * 7 + 3) % 256 for i in range(n))
        lines.append("sha\t%s\t%s" % (data.hex(), hashlib.sha256(data).hexdigest()))
    for n in range(0, 10):
        data = bytes((i * 31 + 5) % 256 for i in range(n))
        lines.append("b64\t%s\t%s" % (data.hex(), base64.b64encode(data).decode()))
    for parts in (["2", "3"], ["start", "0"], ["1", "99999"], ["a", "b", "c"], ["start", "17"], ["0", "0"], ["x"]):
        key = hashlib.sha256("\0".join(parts).encode("utf-8")).hexdigest()[:12]
        lines.append("key\t%s\t%s" % (key, "\t".join(parts)))
    return "\n".join(lines) + "\n"


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--cc", default="gcc")
    p.add_argument("--cxx", default="g++")
    a = p.parse_args()
    json_dir = ROOT / "third_party" / "nlohmann" / "include"
    wire = ROOT / "host" / "archipelia" / "ap_wire.h"
    if not (json_dir / "nlohmann" / "json.hpp").exists() or not wire.exists():
        print("SKIP: archipelia client: third_party/nlohmann or host/archipelia/ap_wire.h is not merged yet")
        return
    with tempfile.TemporaryDirectory(prefix="triforce-archipelia-client-") as tmp:
        tmp = Path(tmp)
        exe = tmp / ("client_test.exe" if os.name == "nt" else "client_test")
        run([a.cxx, "-std=c++20", "-Wall", "-Wextra", "-I" + str(AP), "-I" + str(json_dir), "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "client_test.cpp")] + [str(AP / s) for s in SOURCES] + STATIC + ["-o", str(exe)])
        vec = tmp / "vectors.txt"
        vec.write_text(vectors(), encoding="utf-8", newline="\n")
        run([str(exe), str(vec)], says="PASS", cwd=str(tmp))
        seed = tmp / ("seed_settings_test.exe" if os.name == "nt" else "seed_settings_test")   # (a seed's settings beside its mod)
        run([a.cxx, "-std=c++20", "-Wall", "-Wextra", "-I" + str(AP), "-I" + str(json_dir), "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "seed_settings_test.cpp")] + [str(AP / s) for s in SOURCES] + STATIC + ["-o", str(seed)])
        run([str(seed)], says="seed settings ok", cwd=str(tmp))
    print("PASS: archipelia client: sha256, base64, record keys, received entries, slot_data, the bridge's lines, settings, errors, hints, a seed's settings beside its mod")


if __name__ == "__main__":
    main()
