// Archipelia: the panel's lines drawn: a gold caption, a fact (label, value on one column), a paragraph, a plated entry, a console line
#include <algorithm>
#include "ap_panel_draw.h"

namespace ap {
namespace {
struct Metrics {
    float px, small, item, gap, w;   // text sizes, an Item's height, the gap between lines, the text's width
};

ImU32 tone_col(PanelLine::Tone t, ImU32 normal) {
    switch (t) {
    case PanelLine::Good: return ui::rgba(130, 215, 120);
    case PanelLine::Wait: return ui::kGoldHi;
    case PanelLine::Bad: return ui::rgba(255, 140, 120);
    default: return normal;
    }
}

/// An Item's plate: a value that fits beside its label stays on that line (right-aligned); a longer one goes under the label
/// across the plate's full width
struct ItemBox {
    bool beside;
    float h, vh;   // the plate's height, the value's wrapped height (under the label)
};

ItemBox item_box(ui::Ctx& c, const PanelLine& l, const Metrics& m) {
    const float inner = m.w - 2 * ui::lu(c, 36);
    const float lw = ui::size_of(c.f.body, m.px, l.label.c_str()).x, vw = ui::size_of(c.f.body, m.px, l.value.c_str()).x;
    if (l.value.empty() || lw + vw + ui::lu(c, 40) <= inner) return {true, m.item, 0};
    const float vh = ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kSoft, l.value.c_str(), inner, false);
    return {false, m.item * 0.78f + vh + ui::lu(c, 26), vh};
}

float line_h(ui::Ctx& c, const PanelLine& l, const Metrics& m, bool first) {
    switch (l.kind) {
    case PanelLine::Heading: return (first ? 0 : ui::lu(c, 24)) + m.px * 1.3f;
    case PanelLine::Text: return ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kInk, l.label.c_str(), m.w, false) + m.gap;
    case PanelLine::Item: return item_box(c, l, m).h + ui::lu(c, 40);   // (the plate's soft rim is 28 units outside it)
    case PanelLine::Log: return ui::para(c, c.f.body, m.small, ImVec2(0, 0), ui::kSoft, l.label.c_str(), m.w, false) + m.small * 0.35f;
    default: return std::max(m.px * 1.45f, ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kInk, l.value.c_str(), m.w - m.w * 0.42f, false) + m.px * 0.45f);   // Fact
    }
}

/// One line at y (its height from line_h); the text at x..x + m.w
void draw_line(ui::Ctx& c, const PanelLine& l, const Metrics& m, float x, float y, float h) {
    std::string t;
    switch (l.kind) {
    case PanelLine::Heading:
        ui::text_mid(c, c.f.strong, m.px, x, y + h - m.px * 0.65f, ui::kGoldHi, l.label.c_str());
        break;
    case PanelLine::Text:
        ui::para(c, c.f.body, m.px, ImVec2(x, y), tone_col(l.tone, ui::kInk), l.label.c_str(), m.w);
        break;
    case PanelLine::Item: {
        const ItemBox box = item_box(c, l, m);
        const float pad = ui::lu(c, 36), inner = m.w - 2 * pad;
        ui::plate(c, ImVec2(x, y), ImVec2(x + m.w, y + box.h));
        const float row = box.beside ? box.h : m.item;   // (the label's row: the whole plate, or its top)
        if (box.beside) {   // (the value keeps what it needs; the label gets the rest)
            const float vw = ui::size_of(c.f.body, m.px, l.value.c_str()).x;
            ui::fit_text(l.label.c_str(), c.f.body, m.px, inner - vw - ui::lu(c, 40), &t);
            ui::text_mid(c, c.f.body, m.px, x + pad, y + row * 0.5f, ui::kInk, t.c_str());
            ui::text_mid_right(c, c.f.body, m.px, x + m.w - pad, y + row * 0.5f, tone_col(l.tone, ui::kSoft), l.value.c_str());
        } else {
            ui::fit_text(l.label.c_str(), c.f.body, m.px, inner, &t);
            ui::text_mid(c, c.f.body, m.px, x + pad, y + row * 0.5f, ui::kInk, t.c_str());
            ui::para(c, c.f.body, m.px, ImVec2(x + pad, y + m.item * 0.78f), tone_col(l.tone, ui::kSoft), l.value.c_str(), inner);
        }
        break;
    }
    case PanelLine::Log:
        ui::para(c, c.f.body, m.small, ImVec2(x, y), tone_col(l.tone, ui::kSoft), l.label.c_str(), m.w);
        break;
    default: {   // Fact: the values on one column at the right
        const float col = m.w * 0.42f;
        ui::fit_text(l.label.c_str(), c.f.body, m.px, col - ui::lu(c, 20), &t);
        ui::text_mid(c, c.f.body, m.px, x, y + m.px * 0.725f, ui::kSoft, t.c_str());
        ui::para(c, c.f.body, m.px, ImVec2(x + col, y + m.px * 0.1f), tone_col(l.tone, ui::kInk), l.value.c_str(), m.w - col);
    }
    }
}
}

void panel_draw(ui::Ctx& c, const Panel& p, float x0, float y0, float x1, float y1) {
    ui::box(c, ImVec2(x0, y0), ImVec2(x1, y1));
    const float pad = ui::lu(c, 50), x = x0 + pad, top = y0 + ui::lu(c, 40), bottom = y1 - ui::lu(c, 36);
    Metrics m{ui::lu(c, 44 * ui::kType), ui::lu(c, 36 * ui::kType), ui::lu(c, 84), 8 * c.s, x1 - x0 - 2 * pad};
    c.d->PushClipRect(ImVec2(x0, y0), ImVec2(x1, y1), true);
    float y = top;
    if (!p.title.empty()) {
        std::string t;
        ui::fit_text(p.title.c_str(), c.f.strong, 24 * c.s, m.w, &t);
        ui::text_mid(c, c.f.strong, 24 * c.s, x, y + 14 * c.s, ui::kInkBright, t.c_str());
        y += 40 * c.s;
    }
    const int n = (int)p.lines.size();
    std::vector<float> h(n);
    float total = 0;
    for (int i = 0; i < n; i++) total += h[i] = line_h(c, p.lines[i], m, i == 0 && p.title.empty());
    std::vector<bool> skip(n, false);
    if (p.log)   // (a console: the oldest of its lines scroll off the top until the rest fits)
        for (int i = 0; i < n && total > bottom - y; i++)
            if (p.lines[i].kind == PanelLine::Log) skip[i] = true, total -= h[i];
    for (int i = 0; i < n && y < bottom; i++) {
        if (skip[i]) continue;
        draw_line(c, p.lines[i], m, x, y, h[i]);
        y += h[i];
    }
    c.d->PopClipRect();
}
}
