"""Archipelia P2a manual smoke (not in run_all): a local Archipelago server and the service Core, with a fake host.

Starts `python MultiServer.py <multidata>` from an Archipelago checkout, builds tests/archipelia/smoke_client.cpp (needs
third_party/apclientpp and nlohmann from P4, host/archipelia/ap_wire.h from P1, ap_channel.h from P3) and runs it
against the slot: the client connects, parses slot_data, sends S, the fake host answers H linked, delivers every D
record and reports every watched location and the goal. The multidata is a seed generated from the pinned OOTRR
apworld plus a dummy second slot (the owner's build does that; it is not made here).

    python tests/archipelia/ap_server_smoke.py --archipelago <checkout> --multidata <file.archipelago> --slot <name>
"""
import argparse
import os
from pathlib import Path
import socket
import subprocess
import sys
import tempfile
import time

ROOT = Path(__file__).resolve().parents[2]
AP = ROOT / "gpu" / "vk" / "archipelia"


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--archipelago", required=True)
    p.add_argument("--multidata", required=True)
    p.add_argument("--slot", required=True)
    p.add_argument("--port", type=int, default=38281)
    p.add_argument("--cxx", default="g++")
    a = p.parse_args()
    apclient = ROOT / "third_party" / "apclientpp"
    if not (apclient / "apclient.hpp").exists():
        raise SystemExit("third_party/apclientpp is not vendored yet (P4)")
    with tempfile.TemporaryDirectory(prefix="triforce-ap-smoke-") as tmp:
        tmp = Path(tmp)
        exe = tmp / "smoke_client.exe"
        sources = [AP / n for n in ("ap_core.cpp", "ap_core_lobby.cpp", "ap_core_rejoin.cpp", "ap_core_events.cpp","ap_client.cpp", "ap_bridge.cpp", "ap_records.cpp", "ap_slotdata.cpp",
                                    "ap_hints.cpp", "ap_datapackage.cpp", "ap_settings.cpp", "ap_paths.cpp", "ap_build.cpp",
                                    "ap_proc.cpp", "ap_errors.cpp", "ap_log.cpp", "net/ws_conn.cpp", "net/ws_target.cpp", "net/sha256.cpp", "net/base64.cpp")]
        cmd = [a.cxx, "-std=c++20", "-DAP_NO_SCHEMA", "-I" + str(AP), "-I" + str(AP / "net"), "-I" + str(apclient),
               "-I" + str(ROOT / "third_party" / "nlohmann" / "include"), str(ROOT / "tests" / "archipelia" / "smoke_client.cpp")]
        cmd += [str(s) for s in sources] + ["-o", str(exe)]
        if os.name == "nt":
            cmd += ["-lwinhttp", "-lcrypt32", "-lbcrypt", "-lws2_32"]
        subprocess.run(cmd, check=True)
        server = subprocess.Popen([sys.executable, str(Path(a.archipelago) / "MultiServer.py"), "--port", str(a.port), a.multidata],
                                  cwd=a.archipelago)
        try:
            for _ in range(100):
                try:
                    socket.create_connection(("localhost", a.port), 0.2).close()
                    break
                except OSError:
                    time.sleep(0.1)
            run = subprocess.run([str(exe), "localhost:%d" % a.port, a.slot, str(tmp), "30"], capture_output=True, text=True)
            print(run.stdout)
            print(run.stderr)
            raise SystemExit(run.returncode)
        finally:
            server.terminate()


if __name__ == "__main__":
    main()
