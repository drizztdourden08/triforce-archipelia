// Archipelia: the Tracker's header, the pause panel's own: its band (MenuHeader_00), the four names across it (Key Items, Threads of
// Time, Map, then ours) on the + menu's four-tab spacing, the chosen page on its own plate (MenuHeaderSelect_00..03, one per
// position), L and R at the ends. The same on all four pages (the chosen one, sel: the Tracker's, or the game's page that runs
// while ours is shut: trk_panel.h panel_header_draw), so the header does not change as the Tracker opens or closes. The
// textures are the owner's game files at run time (trk_panel_skin.h); a missing one falls back to the options' banner
#include <algorithm>
#include "trk_page_state.h"
#include "trk_panel.h"
#include "trk_panel_names.h"

namespace ap::trk {
namespace {
constexpr float kStepU = 460, kNameY = 996, kPlateY = 958, kPlateW = 540, kPlateH = 276, kEndU = 990, kFadeMs = 150;
// (the band is 32 units taller than the game's, 658: the game's own chosen plate, at its three-tab places under ours, hangs a few
// units below its band's edge, and this covers it whole; our plates reach as far below ours)
constexpr float kBandTop = 1080, kBandH = 690, kHitBottom = 880;

/// what was drawn from vertex `from` on, at strength f (the panel's fade: trk_panel.h PanelFade)
void fade_from(ui::Ctx& c, int from, float f) {
    if (f < 1)
        for (int i = from; i < c.d->VtxBuffer.Size; i++) c.d->VtxBuffer[i].col = ui::alpha(c.d->VtxBuffer[i].col, f);
}

std::string tab_name(int i) { return i < kGameTabs ? panel_name(i) : std::string(kTabNames[i]); }

/// The chosen plate's strength, 0 to 1: the game's tab change keeps the band and the names still, drops the old plate at once and
/// fades the new one in over about 150 ms (8 to 10 frames at 60 per second) from the change itself; the panel comes with it whole
float plate_alpha() {
    const int64_t at = panel_turned();
    return at ? std::clamp((float)(now_ms() - at) / kFadeMs, 0.0f, 1.0f) : 1.0f;
}

/// The longest of the names fits a step with room (at least 20 units) between neighbours: all of them one size
float name_px(ui::Ctx& c, const std::string* names, int n) {
    const float room = ui::lu(c, kStepU - 20);
    float px = ui::lu(c, 54 * ui::kType);
    for (int i = 0; i < n; i++)
        while (px > ui::lu(c, 30) && ui::size_of(c.f.strong, px, names[i].c_str()).x > room) px -= 0.5f * c.s;
    return px;
}

void draw_plate(ui::Ctx& c, int pos, float x, float a) {
    const ImVec2 p0 = ui::at(c, x - kPlateW * 0.5f, kPlateY + kPlateH * 0.5f), p1 = ui::at(c, x + kPlateW * 0.5f, kPlateY - kPlateH * 0.5f);
    const std::string key = "panel_tab_" + std::to_string(pos);
    if (const auto* t = ui::skin(key.c_str())) ui::image(c, t, p0, p1, ui::alpha(IM_COL32_WHITE, a));
    else c.d->AddRectFilled(p0, p1, ui::alpha(ui::kTabInset, a));
}

/// L and R: the game's icons on a controller, the keys' caps on the keyboard, at the names' height
void draw_ends(ui::Ctx& c, float ty) {
    for (int i = 0; i < 2; i++) {
        const float x = ui::at(c, i ? kEndU : -kEndU, 0).x;
        if (c.pad && c.f.glyph) {
            const char* code = i ? ui::kIconR : ui::kIconL;
            const ImVec2 sz = ui::size_of(c.f.glyph, ui::lu(c, 90), code);
            c.d->AddText(c.f.glyph, ui::lu(c, 90), ImVec2(x - sz.x * 0.5f, ty - sz.y * 0.5f + ui::lu(c, 2)), ui::kInk, code);
            continue;
        }
        const char* label = c.pad ? (i ? "R" : "L") : (i ? c.key_tab_r : c.key_tab_l);
        const float kh = ui::lu(c, 62), kw = std::max(kh, ui::size_of(c.f.strong, ui::lu(c, 40), label).x + ui::lu(c, 30));
        c.d->AddRectFilled(ImVec2(x - kw * 0.5f, ty - kh * 0.5f), ImVec2(x + kw * 0.5f, ty + kh * 0.5f), ui::kInk, ui::lu(c, 14));
        ui::text_mid_centre(c, c.f.strong, ui::lu(c, 40), x, ty, ui::rgba(40, 30, 20), label);
    }
}
}

void draw_tabs(ui::Ctx& c, PState& s, int sel, float band_a, float names_a) {
    constexpr int tabs = kGameTabs + 1;   // (four: the + menu's header has four tabs, so its spacing and its plates serve)
    const int band0 = c.d->VtxBuffer.Size;
    if (const auto* band = ui::skin("panel_band")) ui::image(c, band, ui::at(c, -1920, kBandTop), ui::at(c, 1920, kBandTop - kBandH));
    else ui::banner(c, ui::banner_height(c));
    fade_from(c, band0, band_a);
    std::string names[tabs];
    for (int i = 0; i < tabs; i++) names[i] = tab_name(i);
    const float px = name_px(c, names, tabs), ty = ui::at(c, 0, kNameY).y, a = plate_alpha() * band_a;   // (the plate goes with the band)
    for (int i = 0; i < tabs; i++) {
        const float u = (i - (tabs - 1) * 0.5f) * kStepU, x = ui::at(c, u, 0).x;
        if (i == sel) draw_plate(c, i, u, a);
        else if (i == s.hover_tab) draw_plate(c, i, u, 0.3f);
        const int name0 = c.d->VtxBuffer.Size;
        ui::text_mid_centre(c, c.f.strong, px, x, ty, ui::kInk, names[i].c_str());
        fade_from(c, name0, names_a);
        const float half = ui::lu(c, kStepU * 0.5f);
        s.tab_rects[i] = i < kGameTabs ? ImVec4(x - half, 0, x + half, ui::at(c, 0, kHitBottom).y) : ImVec4();
    }
    const int ends0 = c.d->VtxBuffer.Size;
    draw_ends(c, ty);
    fade_from(c, ends0, names_a);
}
}
