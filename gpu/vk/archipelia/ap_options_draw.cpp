// Archipelia: the Options step drawn: the toggles, the Randomizer's settings in a container the right stick and the wheel scroll, a hint
#include <algorithm>
#include "ap_content_draw.h"
#include "ap_options_lines.h"

namespace ap {
namespace {
struct Metrics {
    float px, page_px, line, head;   // pixels: the settings' text, the page headings' text, a line's height, a page heading's
};

Metrics metrics(ui::Ctx& c) {
    return {ui::lu(c, 46 * ui::kType), ui::lu(c, 52 * ui::kType), ui::lu(c, 74), ui::lu(c, 104)};
}

float line_height(const ViewLine& l, const Metrics& m) { return l.kind == ViewLine::Setting ? m.line : l.kind == ViewLine::Page ? m.head : m.line; }

void line_draw(ui::Ctx& c, const ViewLine& l, const Metrics& m, float x0, float x1, float y, float h) {
    std::string t;
    const float mid = y + h * 0.5f;
    switch (l.kind) {
    case ViewLine::Page: ui::text_mid(c, c.f.strong, m.page_px, x0, y + h * 0.62f, ui::kGoldHi, l.label.c_str()); break;
    case ViewLine::Section: ui::text_mid(c, c.f.strong, m.px, x0, mid, ui::kInkBright, l.label.c_str()); break;
    case ViewLine::Text: ui::text_mid(c, c.f.body, m.px, x0, mid, ui::kSoft, l.label.c_str()); break;
    default: {
        const float w = x1 - x0, vw = std::min(ui::size_of(c.f.body, m.px, l.value.c_str()).x, w * 0.5f);
        ui::fit_text(l.label.c_str(), c.f.body, m.px, w - vw - ui::lu(c, 40), &t);
        ui::text_mid(c, c.f.body, m.px, x0, mid, l.dim ? ui::kSoft : ui::kInk, t.c_str());
        ui::fit_text(l.value.c_str(), c.f.body, m.px, w * 0.5f, &t);
        ui::text_mid_right(c, c.f.body, m.px, x1, mid, ui::kSoft, t.c_str());
    }
    }
}

/// The container: the lines from the scroll's place, clipped to it; a thin bar at its right edge shows where they are
void view_draw(ui::Ctx& c, State& s, float x0, float y0, float x1, float y1) {
    const Metrics m = metrics(c);
    const float pad = ui::lu(c, 36), bar = ui::lu(c, 10), top = y0 + pad, vh = y1 - y0 - 2 * pad;
    float total = 0;
    for (const ViewLine& l : s.view_lines) total += line_height(l, m);
    const float most = std::max(0.0f, total - vh), unit = ui::lu(c, 1);
    s.view_scroll = std::max(0.0f, std::min(s.view_scroll, most / unit));
    ui::plate(c, ImVec2(x0, y0), ImVec2(x1, y1));
    c.d->PushClipRect(ImVec2(x0, y0 + ui::lu(c, 6)), ImVec2(x1, y1 - ui::lu(c, 6)), true);
    float y = top - s.view_scroll * unit;
    for (const ViewLine& l : s.view_lines) {
        const float h = line_height(l, m);
        if (y + h > y0 && y < y1) line_draw(c, l, m, x0 + pad, x1 - pad - bar - ui::lu(c, 20), y, h);
        y += h;
    }
    c.d->PopClipRect();
    if (most <= 0) return;
    const float th = std::max(ui::lu(c, 50), vh * vh / total), ty = top + (vh - th) * (s.view_scroll * unit / most);
    c.d->AddRectFilled(ImVec2(x1 - pad * 0.5f - bar, ty), ImVec2(x1 - pad * 0.5f, ty + th), ui::kGold, bar * 0.5f);
}
}

void options_scroll(State& s, const Input& in) {
    if (s.info.step != 2 || s.info.in_session) return;
    s.view_scroll = std::max(0.0f, s.view_scroll + in.stick * 14.0f - in.wheel * 110.0f);   // (layout units)
}

void options_draw(ui::Ctx& c, State& s, float x0, float x1, float y0, float y1) {
    const float gap = 8 * c.s, toggles = 2 * ui::lu(c, 112) + gap;
    content_draw(c, s, x0, x1, y0, y0 + toggles + 1);   // (the two switches: the settings under them are not rows)
    float y = y0 + toggles + gap;
    ui::text_mid(c, c.f.strong, 22 * c.s, x0 + ui::lu(c, 30), y + ui::lu(c, 38), ui::kGoldHi, "Randomizer settings (read only)");
    y += ui::lu(c, 76) + gap;
    const float hpx = ui::lu(c, 40 * ui::kType);
    const char* hint = "Randomizer options are set on the Randomizer page, the same way as when you play the randomizer alone.";
    const float hh = ui::para(c, c.f.body, hpx, ImVec2(0, 0), ui::kSoft, hint, x1 - x0 - ui::lu(c, 60), false);
    const float hy = y1 - hh;
    view_draw(c, s, x0, y, x1, std::max(y + ui::lu(c, 200), hy - gap - ui::lu(c, 20)));
    ui::para(c, c.f.body, hpx, ImVec2(x0 + ui::lu(c, 30), hy), ui::kSoft, hint, x1 - x0 - ui::lu(c, 60));
}
}
