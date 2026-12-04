// Archipelia: the content column's rows and the action line drawn
#include <algorithm>
#include "ap_content_draw.h"

namespace ap {
float content_height(ui::Ctx& c, const State& s, float width) {
    const float gap = 8 * c.s;
    float h = 0;
    for (const Row& r : s.rows)
        if (r.place == Row::List) h += row_height(c, r, gap, width) + gap;
    return std::max(0.0f, h - gap);
}

void content_draw(ui::Ctx& c, State& s, float x0, float x1, float y0, float y1) {
    const float gap = 8 * c.s;
    std::vector<int> at;
    for (int i = 0; i < (int)s.rows.size(); i++)
        if (s.rows[i].place == Row::List) at.push_back(i);
    const int n = (int)at.size();
    const auto p = std::find(at.begin(), at.end(), s.sel);
    const int pos = p == at.end() ? -1 : (int)(p - at.begin());
    auto fits = [&](int from, int to) {
        float h = 0;
        for (int k = from; k <= to; k++) h += row_height(c, s.rows[at[k]], gap, x1 - x0) + gap;
        return h - gap <= y1 - y0;
    };
    // The cursor's row stays in view; on the first selectable row the lines above it show too, on the last the lines under it
    auto pick = [&](int k) { return row_selectable(s.rows[at[k]]); };
    int top_row = pos, end_row = pos;
    if (pos >= 0) {
        bool any_before = false, any_after = false;
        for (int k = 0; k < n; k++) {
            if (k < pos && pick(k)) any_before = true;
            if (k > pos && pick(k)) any_after = true;
        }
        if (!any_before) top_row = 0;
        if (!any_after) end_row = n - 1;
    }
    s.first = std::max(0, std::min(s.first, std::max(0, n - 1)));
    s.content_box = ImVec4(x0, y0, x1, y1);
    if (s.follow && pos >= 0 && top_row < s.first) s.first = top_row;
    while (s.follow && pos >= 0 && s.first < pos && !fits(s.first, end_row)) s.first++;
    while (s.first > 0 && fits(s.first - 1, n - 1)) s.first--;   // (scrolled by the wheel: the last row no higher than the box's foot)
    float y = y0;
    for (int k = s.first; k < n; k++) {
        const Row& r = s.rows[at[k]];
        const float h = row_height(c, r, gap, x1 - x0);
        if (y + h > y1 + 0.5f) break;
        const ImVec2 a(x0, y), b(x1, y + h);
        if (r.kind != Row::Heading) s.rects[at[k]] = ImVec4(a.x, a.y, b.x, b.y);
        draw_row(c, r, a, b, at[k] == s.sel && !s.edit.on && !s.list_focus && pick(k));
        y += h + gap;
    }
}
}
