"""Archipelia Tracker with no room (gpu/vk/archipelia/tracker): the seed found in the mods folder and its patch, the received items
kept on disk (a missing or damaged file is an empty list), the store keeping its list when the room connects, the panel header's fade.

tests/archipelia/tracker_offline_test.cpp is compiled from the Tracker's pure files and the client files they use, and run in a
temporary folder. It never runs ootrr.exe.

Takes the nlohmann header from the repo unless told otherwise (it says in one line when it lacks it, exit 0):
  NLOHMANN_INCLUDE_DIR      the folder that holds nlohmann/json.hpp (default: third_party/nlohmann/include)

    python -I -B tests/test_archipelia_tracker.py [--cxx g++]
"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
AP = ROOT / "gpu" / "vk" / "archipelia"
# Windows: link the C++ runtime in, so the test exe loads without the compiler's DLLs beside it.
STATIC = ["-static"] if os.name == "nt" else []

SOURCES = ["tracker/trk_offline.cpp", "tracker/trk_received.cpp", "tracker/trk_hinted.cpp", "tracker/trk_buy.cpp", "tracker/trk_patch.cpp", "tracker/trk_area.cpp", "tracker/trk_shown_name.cpp", "tracker/trk_store.cpp",
           "tracker/trk_view.cpp", "tracker/trk_panel.cpp", "tracker/trk_panel_names.cpp", "ap_log.cpp", "ap_paths.cpp", "ap_build.cpp", "ap_settings.cpp", "ap_proc.cpp",
           "ap_run.cpp", "ap_seed_settings.cpp", "lobby/lobby_zip.cpp", "lobby/lobby_inflate.cpp"]


def check(cond, what):
    if not cond:
        raise SystemExit("FAIL: " + what)


def source_checks():
    """The files the test build cannot compile (ImGui, the game's host): what they say about the overlay's hiding and the sounds."""
    feed = (AP / "tracker" / "trk_ov_feed.cpp").read_text(encoding="utf-8")
    show = feed[feed.index("bool showing()"):]
    for part in ("panel_page() == kPanelNone", "!panel_runs()", "!paused()", "hud_up()", "menu_is_open()"):
        check(part in show, "the on-screen tracker's showing() does not hide on " + part)
    menu = (ROOT / "gpu" / "vk" / "vk_menu.cpp").read_text(encoding="utf-8")
    check("if (id == HOS_OPT_AP_PAUSED) return ap::trk::paused_set();" in menu, "HOS_OPT_AP_PAUSED is not routed in menu_option_set")
    check("if (id == HOS_OPT_AP_HUD_UP) return ap::trk::hud_up_set(value != 0);" in menu, "HOS_OPT_AP_HUD_UP is not routed in menu_option_set")
    wide = (ROOT / "host" / "hos_wide_ui.c").read_text(encoding="utf-8")
    check("ap_hudshown_screen(screen, vtable);" in wide, "the host does not look at the game's HUD screen after its update")
    host = (ROOT / "host" / "oot_menu.c").read_text(encoding="utf-8")
    check(host.count("HOS_OPT_AP_PAUSED") >= 2 and "from_pause" in host, "the host does not tell HOS_OPT_AP_PAUSED in both halves")
    check("tick_sound_done = true;   // (the game's page turn" in menu, "the Tracker's opening adds a second sound")


def main():
    source_checks()
    parser = argparse.ArgumentParser()
    parser.add_argument("--cxx", default="g++")
    args = parser.parse_args()
    json_dir = os.environ.get("NLOHMANN_INCLUDE_DIR") or str(ROOT / "third_party" / "nlohmann" / "include")
    if not (Path(json_dir) / "nlohmann" / "json.hpp").is_file():
        print("skipped: no folder holding nlohmann/json.hpp (NLOHMANN_INCLUDE_DIR, or third_party/nlohmann/include)")
        return
    missing = [s for s in SOURCES if not (AP / s).is_file()]
    check(not missing, "missing sources: " + ", ".join(missing))
    flags = (subprocess.CREATE_NO_WINDOW | subprocess.BELOW_NORMAL_PRIORITY_CLASS) if os.name == "nt" else 0
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / ("tracker_offline_test.exe" if os.name == "nt" else "tracker_offline_test")
        build = [args.cxx, "-std=c++20", "-O0", "-Wall", "-I", str(AP), "-I", json_dir, "-I", str(ROOT / "host" / "archipelia"),
                 str(ROOT / "tests" / "archipelia" / "tracker_offline_test.cpp")] + [str(AP / s) for s in SOURCES] + STATIC + ["-o", str(exe)]
        built = subprocess.run(build, creationflags=flags, capture_output=True, text=True, encoding="utf-8", errors="replace")
        check(built.returncode == 0, "build:\n" + built.stdout + built.stderr)
        ran = subprocess.run([str(exe)], creationflags=flags, capture_output=True, text=True, encoding="utf-8", errors="replace", cwd=tmp)
        check(ran.returncode == 0 and "tracker offline ok" in ran.stdout, "tracker_offline_test:\n" + ran.stdout + ran.stderr)
    print("test_archipelia_tracker: ok")


if __name__ == "__main__":
    main()
