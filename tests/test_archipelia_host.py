"""Archipelia host logic (host/archipelia/*.c except ap_osfs.c, ap_gamedata_oot.c, ap_link.c, ap_link_life.c, ap_slothook.c and the Load list's ap_load*.c,
which need the host build).

Compiled and run here: tests/archipelia/host_logic_test.c and host_logic_*.c (one program) with the fake game (tests/archipelia/fake_gamedata.c): the seed
state for Seed flag -1/0/1, locations on two reads, the goal, the Deliverer (ask, Got, pause, retry), DeathLink out and in,
`N keep` order, the room file round trip, crash counting and the mod switch on a fake file system; tests/archipelia/chest_clear_test.c: the chest tool's bounded A presses on an event it did not start, never on Open, and the chest that opened (I-81, I-84); tests/archipelia/chest_watch_test.c:
a chest's check from the room's `L` line and the game's own flag hash, none for a chest the room does not list (I-80); tests/archipelia/bind_test.c: a save file's binding to a room;
tests/archipelia/slot_test.c: each save's seed, and the saves a room may use (I-78); tests/archipelia/loadorder_test.c: which
save each entry of the game's Load list shows, from its caption's time, and what it is to a run (I-78);
tests/archipelia/mapcompass_test.c: a `remove` maps and compasses seed holds none, its setting read beside the seed's mod.

    python -I -B tests/test_archipelia_host.py [--cc gcc]
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

RUN_ALL_ARGS = ["--cc", "gcc", "--cxx", "g++"]

ROOT = Path(__file__).resolve().parents[1]
LOGIC = ["ap_out.c", "ap_names.c", "ap_roomfile.c", "ap_watch.c", "ap_deliver.c", "ap_deliver_busy.c", "ap_owed.c", "ap_deathlink.c", "ap_session.c", "ap_modswitch.c", "ap_bindgate.c", "ap_slotgate.c"]

HOST_LOGIC = ["host_logic_test.c", "host_logic_fixtures.c", "host_logic_session_test.c", "host_logic_watch_test.c",
              "host_logic_delivery_test.c", "host_logic_owed_test.c", "host_logic_deathlink_test.c", "host_logic_roomfile_test.c", "host_logic_modswitch_test.c"]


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
    p.add_argument("--cxx", default="c++")   # (unused here; run_all passes both)
    a = p.parse_args()
    for name in LOGIC:
        source = ROOT / "host" / "archipelia" / name
        check(source.exists(), "host/archipelia/%s is missing" % name)
        check("windows.h" not in source.read_text(encoding="utf-8"), name + " includes windows.h")
    with tempfile.TemporaryDirectory(prefix="triforce-archipelia-") as tmp:
        exe = Path(tmp) / "host_logic.exe"
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"), "-I" + str(ROOT / "tests" / "archipelia"),
             *(str(ROOT / "tests" / "archipelia" / n) for n in HOST_LOGIC), str(ROOT / "tests" / "archipelia" / "fake_gamedata.c")]
            + [str(ROOT / "host" / "archipelia" / n) for n in LOGIC] + ["-o", str(exe)])
        run([str(exe)], says="host logic ok", cwd=tmp, env=dict(os.environ, AP_TEST_DIR=tmp))
        chest = Path(tmp) / "chest_watch.exe"   # (a chest's check through the watch, the game's flag hashes: I-80)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"), "-I" + str(ROOT / "tests" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "chest_watch_test.c"), str(ROOT / "tests" / "archipelia" / "fake_gamedata.c")]
            + [str(ROOT / "host" / "archipelia" / n) for n in LOGIC] + ["-o", str(chest)])
        run([str(chest)], says="chest watch ok", cwd=tmp, env=dict(os.environ, AP_TEST_DIR=tmp))
        stand = Path(tmp) / "chest_stand.exe"   # (the chest tool's stand points: ap_chest_stand.h, plain geometry: I-81)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "chest_stand_test.c"), str(ROOT / "host" / "archipelia" / "ap_chest_stand.c"),
             "-o", str(stand), "-lm"])
        run([str(stand)], says="chest stand ok", cwd=tmp)
        clear = Path(tmp) / "chest_clear.exe"   # (the chest tool's bounded A presses on an event it did not start: I-81)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "chest_clear_test.c"), str(ROOT / "host" / "archipelia" / "ap_chest_clear.c"),
             str(ROOT / "host" / "archipelia" / "ap_chest_flip.c"),
             "-o", str(clear)])
        run([str(clear)], says="chest clear ok", cwd=tmp)
        flag = Path(tmp) / "flag_parse.exe"   # (the flag tool's "!flag" arguments, the goal's name: ap_flag_parse.h, I-80)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "flag_parse_test.c"), str(ROOT / "host" / "archipelia" / "ap_flag_parse.c"),
             "-o", str(flag)])
        run([str(flag)], says="flag parse ok", cwd=tmp)
        byml = Path(tmp) / "chest_byml.exe"   # (a chest's place, room and the chests near it in a map file: ap_chest_byml.h)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "chest_byml_test.c"), str(ROOT / "host" / "archipelia" / "ap_chest_byml.c"),
             "-o", str(byml), "-lm"])
        run([str(byml)], says="chest byml ok", cwd=tmp)
        bind = Path(tmp) / "bind.exe"   # (a save file's binding to a room: ap_bind.h, ap_bindgate.c)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "bind_test.c"), str(ROOT / "host" / "archipelia" / "ap_bindgate.c"),
             str(ROOT / "host" / "archipelia" / "ap_slotgate.c"), "-o", str(bind)])
        run([str(bind)], says="bind ok", cwd=tmp)
        slot = Path(tmp) / "slot.exe"   # (each save's seed: ap_slotbind.h, ap_slotgate.c, asked by ap_bindgate.c)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "slot_test.c"), str(ROOT / "host" / "archipelia" / "ap_bindgate.c"),
             str(ROOT / "host" / "archipelia" / "ap_slotgate.c"), "-o", str(slot)])
        run([str(slot)], says="slot ok", cwd=tmp)
        mapcompass = Path(tmp) / "mapcompass.exe"   # (a `remove` seed's maps and compasses cleared: ap_mapcompass.h, ap_seedopts.h)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"), "-I" + str(ROOT / "tests" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "mapcompass_test.c"), str(ROOT / "tests" / "archipelia" / "fake_gamedata.c"),
             str(ROOT / "host" / "archipelia" / "ap_mapcompass.c"), str(ROOT / "host" / "archipelia" / "ap_seedopts.c"), "-o", str(mapcompass)])
        run([str(mapcompass)], says="mapcompass ok", cwd=tmp)
        lizalfos = Path(tmp) / "lizalfos.exe"   # (the Dodongo's Cavern Lizalfos fix: the raw zstd frame, the four bools, the saved values: ap_lizalfos_patch.h)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"), "-I" + str(ROOT / "tests" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "lizalfos_test.c"), str(ROOT / "tests" / "archipelia" / "fake_gamedata.c")]
            + [str(ROOT / "host" / "archipelia" / n) for n in ("ap_zstd_raw.c", "ap_byml_refs.c", "ap_chest_byml.c", "ap_lizalfos_patch.c", "ap_lizalfos_flags.c")]
            + ["-o", str(lizalfos), "-lm"])
        run([str(lizalfos)], says="lizalfos ok", cwd=tmp)
        push = Path(tmp) / "push_curve.exe"   # (a pushed statue's step in half the time: ap_push_curve.h)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "push_curve_test.c"), str(ROOT / "host" / "archipelia" / "ap_push_curve.c"), "-o", str(push)])
        run([str(push)], says="push curve ok", cwd=tmp)
        order = Path(tmp) / "loadorder.exe"   # (the Load list's entries: ap_caption.h, ap_loadorder.h, header only)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "loadorder_test.c"), "-o", str(order)])
        run([str(order)], says="loadorder ok", cwd=tmp)
        song = Path(tmp) / "songrule.exe"   # (A on the song sheet, taken or left to the game: ap_songrule.h, header only)
        run([a.cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I" + str(ROOT / "host" / "archipelia"),
             str(ROOT / "tests" / "archipelia" / "songrule_test.c"), "-o", str(song)])
        run([str(song)], says="song rule ok", cwd=tmp)
    print("PASS")


main()
