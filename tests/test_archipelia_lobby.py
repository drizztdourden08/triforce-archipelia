"""Archipelia lobby port (gpu/vk/archipelia/lobby, gpu/vk/archipelia/options): the pure parts, against the lobby-protocol fixtures.

tests/archipelia/lobby_test.cpp is compiled from the pure files (messages, parser, files, address, SHA-256, base64, the options
writer) and run on X:/archipelia/packages/lobby-protocol/fixtures: every server frame parses, the file download of
file-download.jsonl gives the 5 bytes and a wrong sha, size or gap is refused, addresses and codes, the OOTRR player YAML.

Needs two things from the machine, and says in one line when it lacks one (exit 0):
  ARCHIPELIA_PROTOCOL_DIR   the lobby-protocol package folder (holds fixtures/)
  NLOHMANN_INCLUDE_DIR      the folder that holds nlohmann/json.hpp

    python -I -B tests/test_archipelia_lobby.py [--cc gcc] [--cxx g++]
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

RUN_ALL_ARGS = ["--cc", "gcc", "--cxx", "g++"]

ROOT = Path(__file__).resolve().parents[1]
ARCH = ROOT / "gpu" / "vk" / "archipelia"

SOURCES = [
    "lobby/lobby_messages.cpp", "lobby/lobby_validate.cpp", "lobby/lobby_parse.cpp", "lobby/lobby_parse_probe.cpp",
    "lobby/lobby_files.cpp", "lobby/lobby_address.cpp",
    "net/base64.cpp", "net/sha256.cpp",
    "options/opt_jscompat.cpp", "options/opt_optioncheck.cpp", "options/opt_optionschema.cpp",
    "options/opt_optionschema_meta.cpp", "options/opt_optionvalues.cpp", "options/opt_playeryaml.cpp",
    "options/opt_playeryaml_import.cpp", "options/opt_yamlemit.cpp", "options/opt_yamlflow.cpp", "options/opt_yamlline.cpp",
    "options/opt_yamlparse.cpp", "options/opt_yamlquoted.cpp", "options/opt_yamlscalar.cpp", "options/opt_ootrr.cpp",
]


def check(cond, what):
    if not cond:
        raise SystemExit("FAIL: " + what)


def run(command):
    flags = (subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS) if os.name == "nt" else 0
    result = subprocess.run(command, creationflags=flags, capture_output=True, text=True, encoding="utf-8", errors="replace")
    check(result.returncode == 0, "%s:\n%s%s" % (" ".join(str(c) for c in command[:1] + command[-2:]), result.stdout, result.stderr))
    return result.stdout


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    protocol = os.environ.get("ARCHIPELIA_PROTOCOL_DIR")
    json_dir = os.environ.get("NLOHMANN_INCLUDE_DIR")
    if not protocol or not (Path(protocol) / "fixtures").is_dir():
        print("skipped: ARCHIPELIA_PROTOCOL_DIR is not set to the lobby-protocol folder")
        return
    if not json_dir or not (Path(json_dir) / "nlohmann" / "json.hpp").is_file():
        print("skipped: NLOHMANN_INCLUDE_DIR is not set to a folder holding nlohmann/json.hpp")
        return
    missing = [s for s in SOURCES if not (ARCH / s).is_file()]
    check(not missing, "missing sources: " + ", ".join(missing))
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / ("lobby_test.exe" if os.name == "nt" else "lobby_test")
        run([args.cxx, "-std=c++20", "-O0", "-Wall", "-I", json_dir, "-I", str(ARCH / "lobby"), "-I", str(ARCH / "options"),
             str(ROOT / "tests" / "archipelia" / "lobby_test.cpp")] + [str(ARCH / s) for s in SOURCES] + ["-o", str(exe)])
        out = run([str(exe), str(Path(protocol) / "fixtures")])
        check("lobby_test: ok" in out, "lobby_test did not say ok:\n" + out)
    print("test_archipelia_lobby: ok")


if __name__ == "__main__":
    main()
