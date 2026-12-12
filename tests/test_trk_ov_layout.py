"""The on-screen tracker's layout math (gpu/vk/archipelia/tracker/trk_ov_layout.cpp, no ImGui, no game): where the HUD's left and
right are on the game's grid (Middle, Screen edges, the 12:5 stop, three screens), the minimap's frame (the game's own and
Custom's, as host/hos_wide_ui.c hud_transform places it), and how blocks of cells stack upward from the bottom left, wrap into
columns and scale down evenly to fit; and what the cells show (trk_ov_cells.cpp: a progressive cell's tier, a weapon's ammunition,
the green tunic always held, the pieces of heart written even at 0), built from a copy that stubs the menu's inventory counts.

    python -I -B tests/test_trk_ov_layout.py [--cxx clang++]
"""
import argparse
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TRK = ROOT / "gpu" / "vk" / "archipelia" / "tracker"
RUN_ALL_ARGS = ["--cxx", "{cxx}"]

PROGRAM = r"""
#include <cmath>
#include <cstdio>
#include "trk_ov_layout.h"
using namespace ap::trk::ov;
static int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL:%d %s\n", __LINE__, #x); fails++; } } while (0)
static bool near(float a, float b, float tol = 0.5f) { return std::fabs(a - b) <= tol; }

int main() {
    // the HUD's span: Middle is the grid; Screen edges the picture, to 12:5, and the middle screen of three
    Span m = hud_span(false, 0, 2560, 1080, 320, 1920);
    CHECK(near(m.x0, 320) && near(m.x1, 2240));
    Span e = hud_span(true, 0, 2560, 1080, 320, 1920);   // 21:9 (2.37)
    CHECK(near(e.x0, 0) && near(e.x1, 2560));
    Span w = hud_span(true, 0, 3840, 1080, 960, 1920);   // 32:9 (3.56): stops at 12:5 (2592 across), centred
    CHECK(near(w.x1 - w.x0, 2592) && near((w.x0 + w.x1) * 0.5f, 1920));
    Span t = hud_span(true, 0, 5760, 1080, 1920, 1920);  // three screens: the middle one
    CHECK(near(t.x0, 1920) && near(t.x1, 3840));
    Span none = hud_span(true, 0, 0, 0, 100, 800);       // no picture known yet
    CHECK(near(none.x0, 100) && near(none.x1, 900));

    // the minimap: the game's frame, then Custom's (clamped on the canvas, scaled about its middle)
    Box d = minimap_box(false, 0, 0, 100);
    CHECK(near(d.x0, 1200) && near(d.x1, 1860) && near(d.y0, -1040) && near(d.y1, -360));
    const Box items = item_frame(false, 0, 0, 100);   // (the counters start under its key, at the box's right edge)
    CHECK(near(items.x0, 1464.5f) && near(items.x1, 1787.5f) && near(items.y0, 613) && near(items.y1, 1031));
    CHECK(near(under_items(items).x, 1749) && near(under_items(items).y, 569));
    const Box item_small = item_frame(true, 0, -10, 80);   // Custom: smaller, a tenth of the height lower
    CHECK(near(under_items(item_small).x, 1626 + 123 * 0.8f) && near(item_small.y0, 822 - 216 - 209 * 0.8f));
    CHECK(near(beside_items(items).x, 1503 - 18) && near(beside_items(items).y, 945));   // (the clocks: left of the box, at its top)
    CHECK(near(beside_items(item_small).x, 1626 - 141 * 0.8f) && near(beside_items(item_small).y, 606 + 123 * 0.8f));
    Box small = minimap_box(true, 0, 0, 80);
    CHECK(near(small.x1 - small.x0, 528) && near(small.y1, -700 + 272));
    Box same = minimap_box(true, 0, 0, 100);
    CHECK(near(same.x0, d.x0) && near(same.y1, d.y1));
    Box moved = minimap_box(true, -10, 5, 100);   // 10% left, 5% up
    CHECK(near(moved.x0, 1200 - 384) && near(moved.y1, -360 + 108));
    Box far = minimap_box(true, 15, 0, 100);      // to the right edge: held in the canvas
    CHECK(far.x1 <= 1920 * 0.99f + 0.5f && far.x1 > d.x1);
    Box big = minimap_box(true, 0, 0, 120);
    CHECK(near(big.x1 - big.x0, 792) && big.x1 <= 1920 * 0.99f + 0.5f);   // (a larger frame is held in the canvas too)
    Box bad = minimap_box(true, 40, 0, 100);      // out of the game's range: its own place
    CHECK(near(bad.x0, 1200));
    Box wide = minimap_box(false, 0, 0, 100, 480, 2400);   // Screen edges on a wider picture: shifted right by ex
    CHECK(near(wide.x0, 1200 + 480) && near(wide.x1, 1860 + 480));
    Box wide_moved = minimap_box(true, -10, 0, 100, 480, 2400);   // Custom moves by a tenth of the wider half (2 * 2400 * 0.1)
    CHECK(near(wide_moved.x0, 1200 + 480 - 480));

    // the blocks: stacked from the bottom, a full column starts the next to its right
    const std::vector<Block> three = {{6, 2}, {6, 2}, {6, 2}};
    Plan p = plan(three, 1000, 400, 72, 6, 22);   // each 150 tall: two fit in a column of 400
    CHECK(p.fits && p.scale == 1.0f && p.at.size() == 3);
    CHECK(near(p.at[0].y, 250) && near(p.at[0].x, 0));
    CHECK(near(p.at[1].y, 250 - 150 - 22) && near(p.at[1].x, 0));
    CHECK(near(p.at[2].y, 250) && p.at[2].x > 6 * 72);
    Plan narrow = plan(three, 460, 400, 72, 6, 22);   // two columns of 438 do not fit across: all smaller, evenly
    CHECK(narrow.scale < 1.0f && narrow.scale >= kMinScale);
    for (size_t i = 0; i < narrow.at.size(); i++)
        CHECK(narrow.at[i].x >= 0 && narrow.at[i].y >= -0.01f && narrow.at[i].x + (6 * 72 + 5 * 6) * narrow.scale <= 460.5f);
    CHECK(narrow.fits);
    Plan tiny = plan(three, 50, 40, 72, 6, 22);       // nothing fits: the smallest scale, placed anyway
    CHECK(!tiny.fits && tiny.scale == kMinScale && tiny.at.size() == 3);
    CHECK(plan({}, 100, 100, 72, 6, 22).at.empty());
    if (!fails) std::puts("the on-screen tracker's layout");
    return fails ? 1 : 0;
}
"""

CELLS = r"""
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include "trk_ov_cells.h"
#include "trk_ov_settings.h"
using namespace ap::trk::ov;
static int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL:%d %s\n", __LINE__, #x); fails++; } } while (0)
std::map<std::string, int> g_counts;   // the stub's inventory: what the menu's counts would say
namespace mkwvk { int menu_item_held(const char* n) { auto it = g_counts.find(n); return it == g_counts.end() ? 0 : it->second; } }

static const Cell* find(int cat, const char* pouch) {
    const Group g = group_of(cat);
    for (int i = 0; i < g.n; i++) if (!std::strcmp(g.cells[i].steps[0].pouch, pouch)) return &g.cells[i];
    return nullptr;
}

int main() {
    Held none;
    // the groups' widths: items 6, equipment 6, upgrades 8 in one line, songs 6 in two, stones and medallions 9 in one
    CHECK(group_of(kItems).cols == 6 && group_of(kEquipment).cols == 6 && group_of(kSongs).cols == 6);
    CHECK(group_of(kUpgrades).cols == 8 && group_of(kUpgrades).n == 8 && group_of(kQuest).cols == 9 && group_of(kQuest).n == 9);
    CHECK(group_of(kSongs).n == 12 && group_of(kItems).n == 22);
    // the separate ammunition cells are gone
    CHECK(!find(kItems, "Item_DekuSeed") && !find(kItems, "Item_Arrow_Normal"));
    // a progressive cell: the best step held, and its number 1 to n
    const Cell* wallet = find(kUpgrades, "Item_Wallet_Medium");
    CHECK(wallet && !look_of(*wallet, none).held && look_of(*wallet, none).tier == -1);
    g_counts["Item_Wallet_Medium"] = 1;
    CHECK(look_of(*wallet, none).held && look_of(*wallet, none).tier == 1);
    g_counts["Item_Wallet_Large"] = 1;
    CHECK(look_of(*wallet, none).tier == 2 && look_of(*wallet, none).icon == "Item_Wallet_Large");
    const Cell* nut = find(kUpgrades, "Item_NutBag_Small");
    g_counts["Item_NutBag_Medium"] = 1;
    CHECK(nut && look_of(*nut, none).tier == 2 && find(kUpgrades, "Item_StickBag_Small"));
    CHECK(look_of(*find(kItems, "Item_Bomb"), none).tier == -1);   // (one step: no tier)
    // a weapon shows its ammunition, only when held
    const Cell* bow = find(kItems, "Weapon_Range_Bow");
    g_counts["Item_Arrow_Normal"] = 25;
    CHECK(bow && !look_of(*bow, none).held && look_of(*bow, none).amount == -1);
    g_counts["Weapon_Range_Bow"] = 1;
    CHECK(look_of(*bow, none).held && look_of(*bow, none).amount == 25 && look_of(*bow, none).tier == -1);
    g_counts["Weapon_Range_SlingShot"] = 1;
    CHECK(look_of(*find(kItems, "Weapon_Range_SlingShot"), none).amount == 0);   // (no seeds: 0 is written)
    // the green tunic is always held
    const Cell* tunic = find(kEquipment, "$always");
    CHECK(tunic && look_of(*tunic, none).held && look_of(*tunic, none).icon == "Armor_Adult_Normal");
    // a song is tinted once held, a silhouette (no tint) before
    const Cell* minuet = find(kSongs, "Item_Melody_ForestMinuet");
    CHECK(minuet && !look_of(*minuet, none).held && look_of(*minuet, none).tint == 0);
    g_counts["Item_Melody_ForestMinuet"] = 1;
    CHECK(look_of(*minuet, none).held && look_of(*minuet, none).tint != 0);
    // the pieces of heart: the game's heart with one quarter, whatever the number found in all (0 too); no seed: no number
    const Cell* pieces = find(kHearts, "$pieces");
    CHECK(pieces && look_of(*pieces, none).held && look_of(*pieces, none).icon == "menu:CollectHeartPiece_00");
    CHECK(look_of(*pieces, none).amount == -1 && look_of(*pieces, none).tier == -1);
    Held zero; zero.seed = true;
    CHECK(look_of(*pieces, zero).amount == 0 && look_of(*pieces, zero).icon == "menu:CollectHeartPiece_00");
    Held two; two.seed = true, two.store = {{"Piece of Heart", 25}, {"Piece of Heart (Treasure Chest Game)", 1}, {"Heart Container", 4}};
    CHECK(look_of(*pieces, two).amount == 26 && look_of(*pieces, two).icon == "menu:CollectHeartPiece_00");
    if (!fails) std::puts("the on-screen tracker's cells");
    return fails ? 1 : 0;
}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cxx", default="clang++")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="trk-ov-layout-") as tmp:
        src, exe = Path(tmp) / "layout.cpp", Path(tmp) / "layout.exe"
        src.write_text(PROGRAM, encoding="utf-8")
        subprocess.run([args.cxx, "-std=c++20", "-O1", "-Wall", "-Wextra", "-Werror", "-I" + str(TRK), str(src),
                        str(TRK / "trk_ov_layout.cpp"), "-o", str(exe)], check=True)
        r = subprocess.run([str(exe)], capture_output=True, text=True)
        if r.returncode:
            raise SystemExit("FAIL: the layout:\n" + r.stdout)
        print(r.stdout.strip())
        cells_src, cells_copy, cells_exe = Path(tmp) / "cells.cpp", Path(tmp) / "trk_ov_cells_copy.cpp", Path(tmp) / "cells.exe"
        cells_src.write_text(CELLS, encoding="utf-8")
        text = (TRK / "trk_ov_cells.cpp").read_text(encoding="utf-8")
        cells_copy.write_text(text.replace('#include "../../vk_menu.h"', "namespace mkwvk { int menu_item_held(const char*); }"), encoding="utf-8")
        subprocess.run([args.cxx, "-std=c++20", "-O1", "-Wall", "-Wextra", "-Werror", "-I" + str(TRK), str(cells_src), str(cells_copy),
                        str(TRK / "trk_icon_names.cpp"), "-o", str(cells_exe)], check=True)
        r = subprocess.run([str(cells_exe)], capture_output=True, text=True)
        if r.returncode:
            raise SystemExit("FAIL: the cells:\n" + r.stdout)
        print(r.stdout.strip())
    print("PASS: the on-screen tracker's layout math")


if __name__ == "__main__":
    main()
