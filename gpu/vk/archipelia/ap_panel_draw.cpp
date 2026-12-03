// Archipelia: the detail panel's box: its title, its lines laid out one under the other (ap_panel_line.cpp draws each), scrolled
// smoothly by layout units and clipped to the box, with the shared scroll bar at its right (ap_scrollbar.h)
#include <algorithm>
#include "ap_layout.h"
#include "ap_panel_draw.h"
#include "ap_panel_line.h"
#include "ap_scrollbar.h"

namespace ap {
float panel_line_height(ui::Ctx& c, const PanelLine& l, float text_w, bool first) { return panel_line_h(c, l, panel_metrics(c, text_w), first); }

void panel_draw(ui::Ctx& c, const Panel& p, float x0, float y0, float x1, float y1, PanelScroll* out) {
    if (out) *out = PanelScroll{};
    if (p.title.empty() && p.lines.empty()) return;   // (nothing to say: no empty plate)
    ui::box(c, ImVec2(x0, y0), ImVec2(x1, y1));
    const float pad = ui::lu(c, space::kBoxSide), x = x0 + pad, top = y0 + ui::lu(c, space::kBoxTop), bottom = y1 - ui::lu(c, space::kBoxBottom);
    PanelMetrics m = panel_metrics(c, x1 - x0 - 2 * pad);   // (the bar lies in the right padding: the text keeps its width)
    m.col = panel_fact_col(c, p, m);
    c.d->PushClipRect(ImVec2(x0, y0), ImVec2(x1, y1), true);
    float y = top;
    if (!p.title.empty()) {   // (wrapped, never cut; it stays while the lines scroll)
        const float tpx = 24 * c.s;
        y += ui::para(c, c.f.strong, tpx, ImVec2(x, y), ui::kInkBright, p.title.c_str(), m.w) + ui::lu(c, space::kParaGap);
    }
    const int n = (int)p.lines.size();
    std::vector<float> h(n);
    float total = 0;
    for (int i = 0; i < n; i++) total += h[i] = panel_line_h(c, p.lines[i], m, i == 0);
    std::vector<bool> skip(n, false);
    if (p.log)   // (a console: the oldest of its lines scroll off the top until the rest fits)
        for (int i = 0; i < n && total > bottom - y; i++)
            if (p.lines[i].kind == PanelLine::Log) skip[i] = true, total -= h[i];
    const float room = bottom - y, most = p.log ? 0.0f : std::max(0.0f, total - room), scroll = std::clamp(p.scroll * ui::lu(c, 1), 0.0f, most);
    if (out) out->max = most / ui::lu(c, 1), out->page = room / ui::lu(c, 1);
    c.d->PushClipRect(ImVec2(x0, y), ImVec2(x1, bottom), true);   // (a line may be cut at the edges)
    float at = y - scroll;
    for (int i = 0; i < n; i++) {
        if (skip[i]) continue;
        if (at + h[i] > y && at < bottom) panel_line_draw(c, p.lines[i], m, x, at, i == 0);
        at += h[i];
    }
    c.d->PopClipRect();
    if (most > 0) {
        const float bx = x1 - pad * 0.5f - ui::lu(c, space::kScrollW) * 0.5f;
        scrollbar_draw(c, bx, bx + ui::lu(c, space::kScrollW), y, bottom, scroll, room, total);
    }
    c.d->PopClipRect();
}
}
