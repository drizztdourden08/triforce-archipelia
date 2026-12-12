"""The Tracker page's hidden items (gpu/vk/archipelia/tracker/trk_items_shown.cpp, no ImGui, no game): nothing of an item is left
in the row of a check not made, all of it is there while shown, and a made check keeps its own.

    python -I -B tests/test_trk_items_shown.py [--cxx clang++]
"""
import argparse
import subprocess
import tempfile
from pathlib import Path

TRK = Path(__file__).resolve().parent.parent / "gpu" / "vk" / "archipelia" / "tracker"
MAIN = r"""
#include <cstdio>
#include "trk_items_shown.h"
using namespace ap::trk;
static int bad;
static void check(bool ok, const char* what) { if (!ok) bad++, std::printf("FAIL %s\n", what); }
int main() {
    Loc l, room;
    l.name = "KF Midos Top Left Chest", l.item = "Hookshot", l.player = "Other", l.own = false, l.progression = true, l.access = Access::Available;
    const Loc& h = as_shown(l, false, room);
    check(h.item == "?" && h.player.empty() && h.own && !h.our_game && !h.progression, "hidden: nothing of the item is left");
    check(h.name == l.name && h.access == l.access, "hidden: the check itself stays");
    check(&as_shown(l, true, room) == &l, "shown: as it is");
    l.access = Access::Checked, l.checked = true;
    check(&as_shown(l, false, room) == &l, "a made check keeps its item");
    l.access = Access::Available, l.checked = false, l.hinted = true;
    check(&as_shown(l, false, room) == &l, "a hinted check shows its item while items are hidden");
    l.access = Access::Locked, l.checked = false, l.hinted = false, l.item.clear();
    check(as_shown(l, false, room).item.empty(), "an item not known stays not known");
    if (!bad) std::puts("PASS");
    return bad != 0;
}
"""

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--cxx", default="clang++")
    cxx = ap.parse_args().cxx
    with tempfile.TemporaryDirectory() as tmp:
        src, copy, exe = Path(tmp) / "main.cpp", Path(tmp) / "shown_copy.cpp", Path(tmp) / "shown.exe"
        src.write_text(MAIN, encoding="utf-8")
        text = (TRK / "trk_items_shown.cpp").read_text(encoding="utf-8")   # (the menu's options stubbed)
        stub = "namespace mkwvk { inline int menu_tracker_items_get() { return 0; } inline void menu_tracker_items_set(int) {} }"
        assert '#include "../../vk_menu.h"' in text
        copy.write_text(text.replace('#include "../../vk_menu.h"', stub), encoding="utf-8")
        subprocess.run([cxx, "-std=c++20", "-Wall", "-Werror", "-I", str(TRK), str(src), str(copy), "-o", str(exe)], check=True)
        return subprocess.run([str(exe)]).returncode


if __name__ == "__main__":
    raise SystemExit(main())
