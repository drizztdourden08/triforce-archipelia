// Archipelia: the menu tab's page drawn: the list of rows at the left, the pane (console, hints, build log) at the right
#include <algorithm>
#include "ap_screens.h"

namespace ap {
namespace {
void draw_row(ui::Ctx& c, const Row& r, ImVec2 a, ImVec2 b, bool sel) {
    const float s = c.s, px = ui::lu(c, 54 * ui::kType), mid = (a.y + b.y) * 0.5f, pad = ui::lu(c, 50);
    std::string t;
    if (r.kind == Row::Info) {
        ui::fit_text(r.label.c_str(), c.f.body, px, b.x - a.x - 2 * pad, &t);
        ui::text_mid(c, c.f.body, px, a.x + pad, mid, ui::kSoft, t.c_str());
        return;
    }
    if (r.kind == Row::Button) {
        ui::button(c, a, b, r.label.c_str(), sel);
        if (!r.value.empty()) {
            ui::fit_text(r.value.c_str(), c.f.body, px * 0.7f, (b.x - a.x) * 0.4f, &t);
            ui::text_mid_right(c, c.f.body, px * 0.7f, b.x - pad, mid, ui::kSoft, t.c_str());
        }
        return;
    }
    ui::text_mid(c, c.f.body, px, a.x + pad, mid, r.dim ? ui::kSoft : ui::kInk, r.label.c_str());
    const ImVec2 va(a.x + (b.x - a.x) * 0.52f, a.y + 6 * s), vb(b.x - pad * 0.4f, b.y - 6 * s);
    ui::value_plate(c, va, vb, r.kind == Row::Toggle && r.on);
    const std::string shown = r.kind == Row::Toggle ? (r.on ? "On" : "Off") : r.value.empty() ? "-" : r.value;
    ui::fit_text(shown.c_str(), c.f.body, px, vb.x - va.x - 2 * pad * 0.5f, &t);
    ui::text_mid_centre(c, c.f.body, px, (va.x + vb.x) * 0.5f, mid, r.kind == Row::Toggle && r.on ? ui::kValueOnInk : ui::kInk, t.c_str());
    if (sel) ui::glow(c, va, vb);
}

void draw_side(ui::Ctx& c, const State& s, float top, float bottom) {
    const float sc = c.s, px = 17 * sc, line = 23 * sc;
    const ImVec2 a(ui::at(c, 470, 0).x, top), b(ui::at(c, 1800, 0).x, bottom);
    ui::box(c, a, b);
    const float x = a.x + ui::lu(c, 60), w = b.x - a.x - 2 * ui::lu(c, 60);
    ui::text_mid(c, c.f.strong, 20 * sc, x, a.y + ui::lu(c, 70), ui::kGoldHi, s.side_title.c_str());
    const float y0 = a.y + ui::lu(c, 70) + 28 * sc;
    const int room = std::max(1, (int)((b.y - ui::lu(c, 50) - y0) / line));
    const int first = std::max(0, (int)s.side.size() - room);   // (the newest lines: as a console shows)
    std::string t;
    for (int i = first; i < (int)s.side.size(); i++) {
        ui::fit_text(s.side[i].c_str(), c.f.body, px, w, &t);
        ui::text_mid(c, c.f.body, px, x, y0 + (i - first) * line + line * 0.5f, ui::kInk, t.c_str());
    }
}

void draw_edit(ui::Ctx& c, const State& s) {
    text_field_set(edit_shown(s.edit));
    if (s.kbd.open && host() && host()->keyboard_draw) {
        Kbd k = s.kbd;
        host()->keyboard_draw(c, k, "Done");
        return;
    }
    c.d->AddRectFilled(ImVec2(0, 0), ImVec2(c.w, c.h), ui::rgba(8, 5, 2, 120));   // (the page behind it darker)
    const float w = ui::lu(c, 1500), h = ui::lu(c, 220);
    const ImVec2 a((c.w - w) * 0.5f, c.h * 0.5f - h * 0.5f), b(a.x + w, a.y + h);
    ui::box(c, a, b);
    const ImVec2 fa(a.x + ui::lu(c, 60), a.y + h * 0.5f - 26 * c.s), fb(b.x - ui::lu(c, 60), a.y + h * 0.5f + 26 * c.s);
    ui::value_plate(c, fa, fb, false);
    text_field_draw(c, ImVec2(fa.x + 14 * c.s, fa.y), ImVec2(fb.x - 14 * c.s, fb.y));
}
}

void page_draw(ui::Ctx& c) {
    State& s = state();
    const float sc = c.s, top = ui::banner_height(c) + 18 * sc, bottom = ui::prompt_bar_top(c) - 10 * sc;
    const float x0 = ui::at(c, -1740, 0).x, x1 = ui::at(c, 290, 0).x;
    const bool unavailable = !available() || !page_started();
    if (unavailable) {
        ui::text_mid_centre(c, c.f.body, ui::lu(c, 54 * ui::kType), (x0 + x1) * 0.5f, top + 60 * sc, ui::kSoft, "Archipelia is not available yet");
    } else if (s.loading) {
        ui::text_mid_centre(c, c.f.body, ui::lu(c, 54 * ui::kType), (x0 + x1) * 0.5f, top + 60 * sc, ui::kSoft, "Loading");
    } else {
        const float rh = ui::lu(c, 124), gap = 8 * sc;
        const int visible = std::max(1, (int)((bottom - top) / (rh + gap))), n = (int)s.rows.size();
        const int first = s.sel < visible ? 0 : s.sel - visible + 1;
        s.rects.assign(n, ImVec4(0, 0, 0, 0));
        for (int i = first; i < n && i < first + visible; i++) {
            const ImVec2 a(x0, top + (i - first) * (rh + gap)), b(x1, a.y + rh);
            s.rects[i] = ImVec4(a.x, a.y, b.x, b.y);
            draw_row(c, s.rows[i], a, b, i == s.sel && !s.edit.on);
        }
        if (!s.side.empty()) draw_side(c, s, top, bottom);
        if (s.edit.on) draw_edit(c, s);
    }
    static const ui::Prompt normal[] = {{ui::kUpDown, "Choose"}, {ui::kConfirm, "Select"}, {ui::kTabs, "Category"}, {ui::kBack, "Back"}};
    static const ui::Prompt typing[] = {{ui::kConfirm, "Done"}, {ui::kBack, "Cancel"}};
    if (s.edit.on) ui::prompt_bar(c, typing, 2);
    else ui::prompt_bar(c, normal, 4);
}
}
