"""Archipelia P2a manual smoke (not in run_all): a local Archipelago server and the service Core, with a fake host.

Starts an Archipelago server on <multidata> (`--server`: the installed ArchipelagoServer.exe, or a checkout's MultiServer.py
run with this Python; the install is only read), builds tests/archipelia/smoke_client.cpp (needs
third_party/apclientpp and nlohmann from P4, host/archipelia/ap_wire.h from P1, ap_channel.h from P3) and runs it
against the slot: the client connects, parses slot_data, sends S, the fake host answers H linked, delivers every D
record and reports every watched location and the goal. The multidata is a seed generated from the pinned OOTRR
apworld plus a dummy second slot (the owner's build does that; it is not made here).

    python tests/archipelia/ap_server_smoke.py [--server <ArchipelagoServer.exe | MultiServer.py>] --multidata <file.archipelago> --slot <name>
"""
import argparse
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
AP = ROOT / "gpu" / "vk" / "archipelia"
INSTALLED_SERVER = Path("C:/ProgramData/Archipelago/ArchipelagoServer.exe")
LLVM_MINGW = Path("X:/triforce-tools/v0.9.0/tools/llvm-mingw/bin")


def first_compiler(llvm_name, fallback):
    llvm = LLVM_MINGW / (llvm_name + ".exe")
    return str(llvm) if llvm.exists() else (shutil.which(fallback) or fallback)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--server", default=str(INSTALLED_SERVER) if INSTALLED_SERVER.exists() else None)
    p.add_argument("--multidata", required=True)
    p.add_argument("--slot", required=True)
    p.add_argument("--port", type=int, default=38281)
    p.add_argument("--cxx", default=first_compiler("clang++", "g++"))
    p.add_argument("--cc", default=first_compiler("clang", "gcc"))   # (miniz.c, plain C)
    a = p.parse_args()
    if not a.server:
        raise SystemExit("--server is required: the Archipelago install has no ArchipelagoServer.exe here")
    apclient = ROOT / "third_party" / "apclientpp"
    if not (apclient / "apclient.hpp").exists():
        raise SystemExit("third_party/apclientpp is not vendored yet (P4)")
    with tempfile.TemporaryDirectory(prefix="triforce-ap-smoke-") as tmp:
        tmp = Path(tmp)
        exe = tmp / "smoke_client.exe"
        sources = [AP / n for n in ("ap_core.cpp", "ap_core_lobby.cpp", "ap_core_rejoin.cpp", "ap_core_events.cpp","ap_client.cpp", "ap_twin.cpp", "ap_bridge.cpp", "ap_bridge_owed.cpp", "ap_detect_extra.cpp", "ap_records.cpp", "ap_slotdata.cpp",
                                    "ap_hints.cpp", "ap_run.cpp", "ap_start_checks.cpp", "ap_datapackage.cpp", "ap_settings.cpp", "ap_paths.cpp", "ap_build.cpp", "ap_seed_settings.cpp", "lobby/lobby_zip.cpp", "lobby/lobby_inflate.cpp",
                                    "ap_proc.cpp", "ap_errors.cpp", "ap_log.cpp", "net/ws_conn.cpp", "net/ws_target.cpp", "net/sha256.cpp", "net/base64.cpp",
                                    "net/sha1.cpp", "net/tcp_socket.cpp", "net/tls_cert.cpp", "net/tls_channel.cpp", "net/ws_frame.cpp",
                                    "net/ws_handshake.cpp", "net/ws_deflate.cpp", "net/ws_session.cpp")]
        miniz = ROOT / "third_party" / "miniz"
        miniz_flags = ["-DMINIZ_NO_ZLIB_COMPATIBLE_NAMES", "-DMINIZ_NO_STDIO", "-DMINIZ_NO_TIME", "-DMINIZ_NO_ARCHIVE_APIS"]
        miniz_obj = tmp / "miniz.o"
        subprocess.run([a.cc, "-O2", "-c", str(miniz / "miniz.c"), "-o", str(miniz_obj)] + miniz_flags, check=True)
        cmd = [a.cxx, "-std=c++20", "-DAP_NO_SCHEMA", "-DAP_NO_DEFAULT_DATA_PACKAGE_STORE", "-I" + str(AP), "-I" + str(AP / "net"), "-I" + str(apclient), "-I" + str(miniz),
               "-I" + str(ROOT / "third_party" / "nlohmann" / "include"), str(ROOT / "tests" / "archipelia" / "smoke_client.cpp")]
        cmd += [str(s) for s in sources] + [str(miniz_obj), "-o", str(exe)]
        if os.name == "nt":
            cmd += ["-static", "-lsecur32", "-lcrypt32", "-lbcrypt", "-lws2_32"]   # (static: the test exe carries its C++ runtime, no DLL beside it)
        subprocess.run(cmd, check=True)
        launch = [sys.executable, a.server] if a.server.endswith(".py") else [a.server]
        server = subprocess.Popen(launch + ["--port", str(a.port), a.multidata], cwd=str(tmp))   # (its own scratch folder: nothing is written beside the server)
        try:
            for _ in range(100):
                try:
                    socket.create_connection(("localhost", a.port), 0.2).close()   # (a bare TCP probe: the server logs it as a 400, harmless)
                    break
                except OSError:
                    time.sleep(0.1)
            run = subprocess.run([str(exe), "localhost:%d" % a.port, a.slot, str(tmp), "30"], capture_output=True, text=True)
            print(run.stdout)
            print(run.stderr)
            raise SystemExit(run.returncode)
        finally:
            server.terminate()
            server.wait(15)   # (gone before its scratch folder is removed)


if __name__ == "__main__":
    main()
