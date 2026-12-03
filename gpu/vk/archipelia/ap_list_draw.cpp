// Archipelia: the Join step's lobby list drawn: a plate per lobby, the Refresh icon (a circular arrow) at the box's top right
#include <algorithm>
#include <cmath>
#include "ap_layout.h"
#include "ap_list_draw.h"
#include "ap_panel_line.h"
#include "ap_scrollbar.h"
#include "ap_spinner.h"

namespace ap {
namespace {
/// A circular arrow in a..b: three quarters of a ring with a head at its end
void refresh_icon(ui::Ctx& c, ImVec2 a, ImVec2 b, ImU32 col) {
    const ImVec2 ctr((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
    const float rad = (b.x - a.x) * 0.28f, a0 = 0.35f, a1 = a0 + 4.5f, th = std::max(1.5f, rad * 0.26f);
    c.d->PathArcTo(ctr, rad, a0, a1, 24);
    c.d->PathStroke(col, 0, th);
    const ImVec2 n(std::cos(a1), std::sin(a1)), t(-std::sin(a1), std::cos(a1)), e(ctr.x + n.x * rad, ctr.y + n.y * rad);
    const float w = th * 1.9f, h = th * 2.6f;   // (the head sits on the arc: its base across the stroke, its tip along the tangent, beyond the ring)
    const ImVec2 base(e.x - t.x * th * 0.5f, e.y - t.y * th * 0.5f);   // (its base starts inside the stroke's end: no gap, no bulge over the ring)
    c.d->AddTriangleFilled(ImVec2(base.x + n.x * w, base.y + n.y * w), ImVec2(base.x - n.x * w, base.y - n.y * w),
                           ImVec2(base.x + t.x * (h + th * 0.5f), base.y + t.y * (h + th * 0.5f)), col);
}

void item_draw(ui::Ctx& c, const LobbyItem& l, ImVec2 a, ImVec2 b, bool lit) {
    const float px = ui::lu(c, 46 * ui::kType), mid = (a.y + b.y) * 0.5f, pad = ui::lu(c, 36);
    std::string t;
    ui::plate(c, a, b, lit);
    if (lit) ui::glow(c, a, b);
    float x = a.x + pad;
    if (l.picked) c.d->AddCircleFilled(ImVec2(x + ui::lu(c, 14), mid), ui::lu(c, 14), ui::kGoldHi), x += ui::lu(c, 50);
    const float fw = ui::size_of(c.f.body, px * 0.8f, l.free.c_str()).x;
    ui::fit_text(l.name.c_str(), c.f.body, px, b.x - pad - fw - ui::lu(c, 40) - x, &t);
    ui::text_mid(c, c.f.body, px, x, mid, l.joinable ? (l.picked ? ui::kGoldHi : ui::kInk) : ui::kSoft, t.c_str());
    ui::text_mid_right(c, c.f.body, px * 0.8f, b.x - pad, mid, ui::kSoft, l.free.c_str());
}

/// With no lobby: the list's own lines (why, per source) from list_first, as the panel draws its lines. They wrap in the box's width;
/// when they are taller than it the wheel scrolls them (never past the end, so the last line shows whole) and the shared bar shows it
void lines_draw(ui::Ctx& c, State& s, float x, float w, float top, float bottom, float bar_x) {
    const int n = (int)s.list_lines.size();
    const PanelMetrics m = panel_metrics(c, w);
    std::vector<float> h((size_t)n);
    float total = 0;
    for (int i = 0; i < n; i++) total += h[(size_t)i] = panel_line_h(c, s.list_lines[(size_t)i], m, i == 0);
    const float room = bottom - top;
    float tail = 0;
    int last = n;   // (the first line from which all the rest fits: the furthest the list scrolls)
    while (last > 0 && tail + h[(size_t)last - 1] <= room) tail += h[(size_t)--last];
    s.list_first = std::max(0, std::min(s.list_first, std::min(last, n - 1)));   // (a line taller than the box alone still shows)
    float before = 0, y = top;
    for (int i = 0; i < s.list_first; i++) before += h[(size_t)i];
    c.d->PushClipRect(ImVec2(x, top), ImVec2(x + w, bottom), true);
    for (int i = s.list_first; i < n && y < bottom; i++) {
        panel_line_draw(c, s.list_lines[(size_t)i], m, x, y, i == s.list_first);
        y += h[(size_t)i];
    }
    c.d->PopClipRect();
    if (total > room) scrollbar_draw(c, bar_x - ui::lu(c, space::kScrollW) * 0.5f, bar_x + ui::lu(c, space::kScrollW) * 0.5f, top, bottom, before, room, total);
}
}

void list_draw(ui::Ctx& c, State& s, float x0, float y0, float x1, float y1) {
    const float pad = ui::lu(c, space::kBoxSide), cy = y0 + ui::lu(c, 40) + 14 * c.s, r = ui::lu(c, 40);
    s.list_box = ImVec4(x0, y0, x1, y1);
    ui::box(c, ImVec2(x0, y0), ImVec2(x1, y1));
    std::string t;
    ui::fit_text("Lobbies", c.f.strong, 24 * c.s, x1 - x0 - 2 * pad - 2 * r - ui::lu(c, 30), &t);
    ui::text_mid(c, c.f.strong, 24 * c.s, x0 + pad, cy, ui::kInkBright, t.c_str());
    const ImVec2 ra(x1 - pad - 2 * r, cy - r), rb(x1 - pad, cy + r);   // (the Refresh icon: no text)
    s.refresh_rect = ImVec4(ra.x, ra.y, rb.x, rb.y);
    ui::value_plate(c, ra, rb);
    if (s.list_focus && s.list_cur < 0) ui::glow(c, ra, rb);
    if (s.scanning) spinner_draw(c, ImVec2((ra.x + rb.x) * 0.5f, cy), r * 0.55f);   // (searching: the spinner in the Refresh plate)
    else refresh_icon(c, ra, rb, ui::kInk);
    const int n = (int)s.lobbies.size();
    s.list_rects.assign(n, ImVec4(0, 0, 0, 0));
    const float top = cy + 40 * c.s + ui::lu(c, 10), bottom = y1 - ui::lu(c, 36);
    if (!n) return lines_draw(c, s, x0 + pad, x1 - x0 - 2 * pad, top, bottom, x1 - pad * 0.5f);
    const float step = ui::lu(c, 92 + 48);
    const int cap = std::max(1, (int)((bottom - top + ui::lu(c, 48)) / step));
    s.list_first = std::max(0, std::min(s.list_first, n - cap));
    if (s.list_focus && s.list_cur >= 0) {   // (the cursor's lobby stays in view)
        if (s.list_cur < s.list_first) s.list_first = s.list_cur;
        if (s.list_cur >= s.list_first + cap) s.list_first = s.list_cur - cap + 1;
    }
    c.d->PushClipRect(ImVec2(x0, top - ui::lu(c, 30)), ImVec2(x1, y1), true);
    for (int i = s.list_first; i < n && i < s.list_first + cap; i++) {
        const float y = top + (i - s.list_first) * step;
        const ImVec2 a(x0 + pad, y), b(x1 - pad, y + ui::lu(c, 92));
        s.list_rects[i] = ImVec4(a.x, a.y, b.x, b.y);
        item_draw(c, s.lobbies[i], a, b, s.list_focus && i == s.list_cur);
    }
    c.d->PopClipRect();
}
}
