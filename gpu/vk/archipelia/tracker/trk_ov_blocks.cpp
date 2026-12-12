// Archipelia: the on-screen tracker's cells and groups of cells (see trk_ov_blocks.h)
#include "trk_ov_blocks.h"
#include <string>
#include "trk_icons.h"
#include "trk_shape.h"

namespace ap::trk::ov {
void edged_at(const Pen& p, ImFont* font, float px, float x, float y, bool right, ImU32 col, const char* text) {
    const float w = ui::size_of(font, px, text).x;
    p.edged(*p.c, font, px, ImVec2(right ? x - w : x, ui::mid_top(font, px, y)), col, text);
}

void draw_cell(const Pen& p, ImVec2 a, const Look& look) {
    if (look.icon.empty()) return;
    const ui::Art* art = icon(look.icon.c_str(), 128);   // (nullptr while it is read: drawn the frame after)
    if (!art) return;
    const ImVec2 b(a.x + p.cell, a.y + p.cell);
    if (!look.held) return draw_silhouette(*p.c, art, a, b);
    if (look.tint) draw_icon_tinted(*p.c, art, a, b, IM_COL32((look.tint >> 16) & 255, (look.tint >> 8) & 255, look.tint & 255, 255));
    else draw_icon(*p.c, art, a, b, false);
    for (int q = 0; q < look.quarters; q++) {   // (a heart's quarters held, on the glass, the same canvas)
        const std::string name = "menu:CollectHeartPiece_0" + std::to_string(q);
        if (const ui::Art* part = icon(name.c_str(), 128)) draw_icon(*p.c, part, a, b, false);
    }
    // (an amount in white; a tier, the step of a progressive item, in gold at the same place: told apart by colour)
    const int number = look.amount >= 0 ? look.amount : look.tier;
    if (number >= 0)
        edged_at(p, p.digits, p.cell * 0.46f, b.x, b.y - p.cell * 0.2f, true, look.amount >= 0 ? ui::kInk : ui::kGoldHi, std::to_string(number).c_str());
}

void draw_group(const Pen& p, const Group& g, const Held& held, ImVec2 origin) {
    for (int i = 0; i < g.n; i++)
        draw_cell(p, ImVec2(origin.x + (i % g.cols) * (p.cell + p.gap), origin.y + (i / g.cols) * (p.cell + p.gap)), look_of(g.cells[i], held));
}

void draw_counts(const Pen& p, const Counts& n, ImVec2 origin) {
    ui::Ctx& c = *p.c;
    const Access marks[3] = {Access::Checked, Access::Available, Access::Locked};   // (done, available, locked)
    const int numbers[4] = {n.checked, n.available, n.locked, n.total};
    const float r = p.cell * 0.2f, line = std::max(1.0f, p.cell * 0.08f), y = origin.y + p.cell * 0.5f, step = p.cell * 2 + p.gap * 2;
    for (int i = 0; i < 4; i++) {
        const float x = origin.x + i * step;
        if (i < 3) {   // (the page's own marks: a tick, the gold diamond, the dim diamond)
            const ImVec2 m(x + p.cell * 0.4f, y);
            if (marks[i] == Access::Available) ui::diamond(c, m, r, ui::kGoldHi);
            else if (marks[i] == Access::Locked) ui::diamond(c, m, r, ui::alpha(ui::kSoft, 0.5f));
            else {
                const ImVec2 p0(m.x - r, m.y), p1(m.x - r * 0.3f, m.y + r * 0.7f), p2(m.x + r, m.y - r * 0.8f);
                c.d->AddLine(p0, p1, ui::kSoft, line), c.d->AddLine(p1, p2, ui::kSoft, line);
            }
        }
        const ImU32 ink = i == 0 ? ui::alpha(ui::kSoft, 0.9f) : i == 1 ? ui::kGoldHi : i == 2 ? ui::kSoft : ui::kInk;
        if (i == 3) edged_at(p, c.f.strong, p.cell * 0.5f, x, y, false, ink, "/");   // (the total: "of", the digits' font has no slash)
        edged_at(p, p.digits, p.cell * 0.5f, x + (i < 3 ? p.cell * 0.8f : p.cell * 0.3f), y, false, ink, std::to_string(numbers[i]).c_str());
    }
}

void draw_rupees(const Pen& p, int rupees, float right, float y) {
    const std::string text = std::to_string(rupees);
    const float px = p.cell * 0.9f, w = ui::size_of(p.digits, px, text.c_str()).x;
    edged_at(p, p.digits, px, right, y, true, ui::kInk, text.c_str());
    if (const ui::Art* art = icon("Obj_Rupee_Green", 128)) {
        const float s = p.cell * 0.85f;
        draw_icon(*p.c, art, ImVec2(right - w - p.gap - s, y - s * 0.5f), ImVec2(right - w - p.gap, y + s * 0.5f), false);
    }
}
}
