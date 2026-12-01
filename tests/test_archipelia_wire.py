"""Archipelia wire grammar (host/archipelia/ap_wire.h): the one header the host (C) and the menu (C++) both compile.

Compiled and run here as C (tests/archipelia/wire_test.c) and as C++ (tests/archipelia/wire_test.cpp): split and format
round trip, empty fields, 8 fields at most, the 4096-byte limit, a tab or newline in a field refused.

    python -I -B tests/test_archipelia_wire.py [--cc gcc] [--cxx g++]
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

RUN_ALL_ARGS = ["--cc", "gcc", "--cxx", "g++"]

ROOT = Path(__file__).resolve().parents[1]


def check(cond, what):
    if not cond:
        raise SystemExit("FAIL: " + what)


def run(command, says=None, **more):
    flags = (subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS) if os.name == "nt" else 0
    result = subprocess.run(command, creationflags=flags, capture_output=True, text=True, encoding="utf-8", errors="replace", **more)
    check(result.returncode == 0 and (says is None or says in result.stdout),
          "%s:\n%s%s" % (" ".join(str(c) for c in command[:1] + command[-2:]), result.stdout, result.stderr))
    return result.stdout


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--cc", default="cc")
    p.add_argument("--cxx", default="c++")
    a = p.parse_args()
    include = "-I" + str(ROOT / "host" / "archipelia")
    with tempfile.TemporaryDirectory(prefix="triforce-archipelia-wire-") as tmp:
        exe = Path(tmp) / "wire_c.exe"
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", include, str(ROOT / "tests" / "archipelia" / "wire_test.c"), "-o", str(exe)])
        run([str(exe)], says="wire c ok")
        exe = Path(tmp) / "wire_cpp.exe"
        run([a.cxx, "-std=c++20", "-Wall", "-Wextra", "-Werror", include, str(ROOT / "tests" / "archipelia" / "wire_test.cpp"), "-o", str(exe)])
        run([str(exe)], says="wire cpp ok")
    print("PASS")


main()
