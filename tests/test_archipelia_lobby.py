"""Archipelia lobby port (gpu/vk/archipelia/lobby, gpu/vk/archipelia/options): the pure parts, against the lobby-protocol fixtures.

tests/archipelia/lobby_test.cpp is compiled from the pure files (messages, parser, files, address, SHA-256, base64, the options
writer) and run on X:/archipelia/packages/lobby-protocol/fixtures: every server frame parses, the file download of
file-download.jsonl gives the 5 bytes and a wrong sha, size or gap is refused, addresses and codes, the OOTRR player YAML.

Needs two things (the nlohmann header is vendored in the repo), and says in one line when it lacks one (exit 0):
  ARCHIPELIA_PROTOCOL_DIR   the lobby-protocol package folder (holds fixtures/)
  NLOHMANN_INCLUDE_DIR      the folder that holds nlohmann/json.hpp (default: third_party/nlohmann/include)

    python -I -B tests/test_archipelia_lobby.py [--cc gcc] [--cxx g++]
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile
import zipfile

RUN_ALL_ARGS = ["--cc", "gcc", "--cxx", "g++"]

ROOT = Path(__file__).resolve().parents[1]
ARCH = ROOT / "gpu" / "vk" / "archipelia"
# Windows: link the C++ runtime in, so the test exe loads without the compiler's DLLs beside it.
STATIC = ["-static"] if os.name == "nt" else []

SOURCES = [
    "lobby/lobby_messages.cpp", "lobby/lobby_validate.cpp", "lobby/lobby_parse.cpp", "lobby/lobby_parse_probe.cpp",
    "lobby/lobby_files.cpp", "lobby/lobby_address.cpp", "lobby/lobby_zip.cpp", "lobby/lobby_inflate.cpp",
    "lobby/lobby_session.cpp", "lobby/lobby_session_end.cpp", "lobby/lobby_session_conn.cpp", "lobby/lobby_sessionmessages.cpp",
    "lobby/lobby_sessionuploads.cpp", "lobby/lobby_session_view.cpp", "lobby/lobby_session_log.cpp", "ap_log.cpp",
    "lobby/lobby_sources.cpp", "lobby/lobby_rows.cpp", "lobby/lobby_seat.cpp",
    "net/base64.cpp", "net/sha256.cpp",
    "options/opt_jscompat.cpp", "options/opt_optioncheck.cpp", "options/opt_optionschema.cpp",
    "options/opt_optionschema_meta.cpp", "options/opt_optionvalues.cpp", "options/opt_playeryaml.cpp",
    "options/opt_playeryaml_import.cpp", "options/opt_yamlemit.cpp", "options/opt_yamlflow.cpp", "options/opt_yamlline.cpp",
    "options/opt_yamlparse.cpp", "options/opt_yamlquoted.cpp", "options/opt_yamlscalar.cpp", "options/opt_ootrr.cpp",
]


def write_apworlds(folder):
    """One apworld per zip method, each holding <package>/archipelago.json: stored, deflated, and a few KB of varied text (dynamic Huffman)."""
    words = ["alpha", "bravo", "charlie", "delta", "echo", "foxtrot", "golf", "hotel", "india", "juliet", "kilo", "lima"]
    varied = " ".join(words[(i * i + 3 * i) % len(words)] + str(i % 17) for i in range(900))
    for name, method, notes in (("stored", zipfile.ZIP_STORED, ""), ("deflated", zipfile.ZIP_DEFLATED, ""),
                                ("dynamic", zipfile.ZIP_DEFLATED, varied)):
        manifest = {"game": "OOTRR", "world_version": "1.2.3", "notes": notes}
        with zipfile.ZipFile(folder / (name + ".apworld"), "w", method) as z:
            z.writestr("ootrr/archipelago.json", json.dumps(manifest))
            z.writestr("ootrr/__init__.py", "# world\n")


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
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    protocol = os.environ.get("ARCHIPELIA_PROTOCOL_DIR")
    json_dir = os.environ.get("NLOHMANN_INCLUDE_DIR") or str(ROOT / "third_party" / "nlohmann" / "include")
    if not protocol or not (Path(protocol) / "fixtures").is_dir():
        print("skipped: ARCHIPELIA_PROTOCOL_DIR is not set to the lobby-protocol folder")
        return
    if not (Path(json_dir) / "nlohmann" / "json.hpp").is_file():
        print("skipped: no folder holding nlohmann/json.hpp (NLOHMANN_INCLUDE_DIR, or third_party/nlohmann/include)")
        return
    missing = [s for s in SOURCES if not (ARCH / s).is_file()]
    check(not missing, "missing sources: " + ", ".join(missing))
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / ("lobby_test.exe" if os.name == "nt" else "lobby_test")
        run([args.cxx, "-std=c++20", "-O0", "-Wall", "-I", json_dir, "-I", str(ARCH / "lobby"), "-I", str(ARCH / "options"),
             str(ROOT / "tests" / "archipelia" / "lobby_test.cpp")] + [str(ARCH / s) for s in SOURCES] + STATIC + ["-o", str(exe)])
        write_apworlds(Path(tmp))
        out = run([str(exe), str(Path(protocol) / "fixtures"), tmp])
        check("lobby_test: ok" in out, "lobby_test did not say ok:\n" + out)
    print("test_archipelia_lobby: ok")


if __name__ == "__main__":
    main()
