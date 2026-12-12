// Archipelia: the Tracker's header: the game's System header with the panel's pages across it (Key Items, Threads of Time,
// Map) and ours after them, the chosen one (sel: the Tracker's, or the game's page that runs while ours is shut: trk_panel.h
// panel_header_draw) on the game's own tab plate, L and R at the ends. As vk_menu.cpp draw_tabs lays
// out the options' tabs, from the same textures (the owner's game files at run time)
#include <algorithm>
#include "trk_page_state.h"

namespace ap::trk {
void draw_tabs(ui::Ctx& c, PState& s, int sel) {
    ui::banner(c, ui::banner_height(c));
    const int tabs = kGameTabs + 1;   // (the step leaves the FPS counter its place between R and the pause menu's rupees)
    const float ty = ui::at(c, 0, 998).y, step = ui::lu(c, 480), hh = ui::banner_height(c);
    float px = ui::lu(c, 54 * ui::kType);   // (smaller until the longest name leaves 40 units inside its step)
    while (px > ui::lu(c, 34) && ui::size_of(c.f.strong, px, "Threads of Time").x > step - ui::lu(c, 40)) px -= 0.5f * c.s;
    const float x0 = c.w * 0.5f - step * (tabs - 1) * 0.5f;
    for (int i = 0; i < tabs; i++) {
        const float x = x0 + i * step;
        if (i == sel) {   // (the game's chosen-category plate, as draw_tabs': tab_select, else MenuHeaderSelect_00 in its brown)
            const ImVec2 m = ui::at(c, 0, 966), a(x - std::min(ui::lu(c, 270), step * 0.5f + ui::lu(c, 40)), m.y - ui::lu(c, 130));
            const ImVec2 b(2 * x - a.x, m.y + ui::lu(c, 130));
            if (const auto* t = ui::skin("tab_select")) ui::image(c, t, a, b);
            else if (const auto* g = ui::skin("MenuHeaderSelect_00")) ui::image(c, g, a, b, ui::rgba(190, 125, 62));
            else c.d->AddRectFilled(ImVec2(x - step * 0.5f, 0), ImVec2(x + step * 0.5f, hh), ui::kTabInset);
        } else if (i == s.hover_tab) {
            c.d->AddRectFilled(ImVec2(x - step * 0.5f + 4 * c.s, ty - ui::lu(c, 60)), ImVec2(x + step * 0.5f - 4 * c.s, ty + ui::lu(c, 60)),
                               ui::rgba(60, 42, 22, 70), 6 * c.s);
        }
        ui::text_mid_centre(c, c.f.strong, px, x, ty, ui::kInk, kTabNames[i]);
        s.tab_rects[i] = i < kGameTabs ? ImVec4(x - step * 0.5f, 0, x + step * 0.5f, hh) : ImVec4();
    }
    for (int i = 0; i < 2; i++) {   // (L and R: the game's icons on a controller, the keys' caps on the keyboard)
        const float x = i ? x0 + (tabs - 1) * step + ui::lu(c, 300) : x0 - ui::lu(c, 300);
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
