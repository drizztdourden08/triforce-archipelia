// Archipelia: the content column's rows and the action line drawn
#include <algorithm>
#include "ap_content_draw.h"

namespace ap {
namespace {
/// A row's height: the Randomizer's line (112 units), a Choice two of them, a Heading the Randomizer's header (76)
float row_h(const ui::Ctx& c, const Row& r, float gap) {
    return r.kind == Row::Choice ? 2 * ui::lu(c, 112) + gap : r.kind == Row::Heading ? ui::lu(c, 76) : ui::lu(c, 112);
}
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
        for (int k = from; k <= to; k++) h += row_h(c, s.rows[at[k]], gap) + gap;
        return h - gap <= y1 - y0;
    };
    s.first = std::max(0, std::min(s.first, std::max(0, n - 1)));
    if (pos >= 0 && pos < s.first) s.first = pos;
    while (pos > s.first && !fits(s.first, pos)) s.first++;
    if (pos > 0 && s.first == pos && s.rows[at[pos - 1]].kind == Row::Heading) s.first = pos - 1;   // (its heading with it)
    float y = y0;
    for (int k = s.first; k < n; k++) {
        const Row& r = s.rows[at[k]];
        const float h = row_h(c, r, gap);
        if (y + h > y1 + 0.5f) break;
        const ImVec2 a(x0, y), b(x1, y + h);
        if (r.kind != Row::Heading) s.rects[at[k]] = ImVec4(a.x, a.y, b.x, b.y);
        draw_row(c, r, a, b, at[k] == s.sel && !s.edit.on && r.kind != Row::Heading);
        y += h + gap;
    }
}

void action_draw(ui::Ctx& c, State& s, float x0, float x1, float y0, float y1) {
    const float bw = ui::lu(c, 400), gap = 12 * c.s, mid = (y0 + y1) * 0.5f;
    float right = x1;
    for (int i = (int)s.rows.size() - 1; i >= 0; i--) {
        if (s.rows[i].place != Row::Action) continue;
        const ImVec2 a(right - bw, mid - ui::lu(c, 45)), b(right, mid + ui::lu(c, 45));
        s.rects[i] = ImVec4(a.x, a.y, b.x, b.y);
        draw_row(c, s.rows[i], a, b, i == s.sel && !s.edit.on);
        right = a.x - gap;
    }
    const float px = ui::lu(c, 46 * ui::kType), w = right - x0 - gap;
    const ImU32 col = s.status_bad ? ui::rgba(255, 140, 120) : ui::kInk;
    const float h = ui::para(c, c.f.body, px, ImVec2(x0, y0), col, s.status.c_str(), w, false);
    ui::para(c, c.f.body, px, ImVec2(x0, std::max(y0, mid - h * 0.5f)), col, s.status.c_str(), w);
}
}
