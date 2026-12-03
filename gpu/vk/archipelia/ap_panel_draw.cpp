// Archipelia: the panel's lines drawn: a gold caption, a fact (label, value on one column), a paragraph, a plated entry, a console line.
// Every gap is a space:: constant (ap_layout.h); heights come from the real wrapped lines
#include <algorithm>
#include "ap_layout.h"
#include "ap_panel_draw.h"
#include "ap_spinner.h"

namespace ap {
namespace {
struct Metrics {
    float px, small, w;   // text sizes, the text's width
    float col;            // a Fact's label column (its value gets the rest)
};

ImU32 tone_col(PanelLine::Tone t, ImU32 normal) {
    switch (t) {
    case PanelLine::Good: return ui::rgba(130, 215, 120);
    case PanelLine::Wait: return ui::kGoldHi;
    case PanelLine::Bad: return ui::rgba(255, 140, 120);
    default: return normal;
    }
}

float u(ui::Ctx& c, float units) { return ui::lu(c, units); }

Metrics metrics_of(ui::Ctx& c, float width) { return {u(c, 44 * ui::kType), u(c, 36 * ui::kType), width, width * 0.42f}; }

/// A card's inner text width: the plate minus its side padding
float inner_w(ui::Ctx& c, const Metrics& m) { return m.w - 2 * u(c, space::kCardSide); }

/// An Item's plate: a value that fits beside its label stays on that line (right-aligned); a longer one goes under the label
/// across the card's inner width, a gap under the title. h: the plate's height (padding top and bottom included)
struct ItemBox {
    bool beside;
    float h;
};

/// The room a waiting Item's spinner takes before its value (a line that waits shows the spinner)
float wait_w(ui::Ctx& c, const PanelLine& l, const Metrics& m) { return l.tone == PanelLine::Wait ? m.px * 0.8f + u(c, space::kMarkGap) * 0.5f : 0; }

ItemBox item_box(ui::Ctx& c, const PanelLine& l, const Metrics& m) {
    const float inner = inner_w(c, m), pads = u(c, space::kCardTop + space::kCardBottom);
    const float lw = ui::size_of(c.f.body, m.px, l.label.c_str()).x, vw = ui::size_of(c.f.body, m.px, l.value.c_str()).x + wait_w(c, l, m);
    if (l.value.empty() || lw + vw + u(c, 40) <= inner) return {true, pads + m.px};
    const float vh = ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kSoft, l.value.c_str(), inner, false);
    return {false, pads + m.px + u(c, space::kTitleGap) + vh};
}

float line_h(ui::Ctx& c, const PanelLine& l, const Metrics& m, bool first) {
    switch (l.kind) {
    case PanelLine::Heading: return (first ? 0 : u(c, space::kHeadAbove)) + m.px + u(c, space::kHeadBelow);
    case PanelLine::Text: return ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kInk, l.label.c_str(), m.w, false) + u(c, space::kParaGap);
    case PanelLine::Section: return u(c, space::kParaGap) * 0.5f + m.px * 0.9f + u(c, space::kHeadBelow) * 0.5f;
    case PanelLine::Item: return item_box(c, l, m).h + u(c, space::kCardGap);
    case PanelLine::Log: return ui::para(c, c.f.body, m.small, ImVec2(0, 0), ui::kSoft, l.label.c_str(), m.w, false) + m.small * 0.35f;
    default: {   // Fact: the label and the value each wrapped in their column (never cut), the taller sets the height
        const float col = m.col;
        const float lh = ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kSoft, l.label.c_str(), col - u(c, 20), false);
        return std::max(lh, ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kInk, l.value.c_str(), m.w - col, false)) + u(c, space::kFactGap);
    }
    }
}

/// A Fact's label column: the values keep the width of the widest one (at most 55 of a hundred of the width), the labels the rest
float fact_col(ui::Ctx& c, const Panel& p, const Metrics& m) {
    float widest = 0;
    bool any = false;
    for (const PanelLine& l : p.lines)
        if (l.kind == PanelLine::Fact) any = true, widest = std::max(widest, ui::size_of(c.f.body, m.px, l.value.c_str()).x);
    if (!any) return m.col;
    return m.w - std::min(widest + u(c, space::kFactGap) * 2, m.w * 0.55f);
}

/// One line at y (its height from line_h); the text at x..x + m.w
void draw_line(ui::Ctx& c, const PanelLine& l, const Metrics& m, float x, float y, bool first) {
    std::string t;
    switch (l.kind) {
    case PanelLine::Heading:
        ui::text(c, c.f.strong, m.px, ImVec2(x, y + (first ? 0 : u(c, space::kHeadAbove))), ui::kGoldHi, l.label.c_str());
        break;
    case PanelLine::Section:
        ui::text(c, c.f.strong, m.px * 0.9f, ImVec2(x, y + u(c, space::kParaGap) * 0.5f), ui::kInkBright, l.label.c_str());
        break;
    case PanelLine::Text:
        ui::para(c, c.f.body, m.px, ImVec2(x, y), tone_col(l.tone, ui::kInk), l.label.c_str(), m.w);
        break;
    case PanelLine::Item: {
        const ItemBox box = item_box(c, l, m);
        const float side = u(c, space::kCardSide), inner = m.w - 2 * side, top = y + u(c, space::kCardTop);
        ui::plate(c, ImVec2(x, y), ImVec2(x + m.w, y + box.h));
        if (box.beside) {   // (the value keeps what it needs; the label gets the rest)
            const float sw = wait_w(c, l, m), vw = ui::size_of(c.f.body, m.px, l.value.c_str()).x + sw;
            if (sw > 0) spinner_draw(c, ImVec2(x + m.w - side - vw + m.px * 0.4f, top + m.px * 0.5f), m.px * 0.34f);
            ui::fit_text(l.label.c_str(), c.f.body, m.px, inner - vw - u(c, 40), &t);
            ui::text(c, c.f.body, m.px, ImVec2(x + side, top), ui::kInk, t.c_str());
            ui::text(c, c.f.body, m.px, ImVec2(x + m.w - side - vw + sw, top), tone_col(l.tone, ui::kSoft), l.value.c_str());
        } else {
            ui::fit_text(l.label.c_str(), c.f.body, m.px, inner, &t);
            ui::text(c, c.f.body, m.px, ImVec2(x + side, top), ui::kInk, t.c_str());
            ui::para(c, c.f.body, m.px, ImVec2(x + side, top + m.px + u(c, space::kTitleGap)), tone_col(l.tone, ui::kSoft), l.value.c_str(), inner);
        }
        break;
    }
    case PanelLine::Log:
        ui::para(c, c.f.body, m.small, ImVec2(x, y), tone_col(l.tone, ui::kSoft), l.label.c_str(), m.w);
        break;
    default: {   // Fact: the values on one column at the right
        const float col = m.col;
        ui::para(c, c.f.body, m.px, ImVec2(x, y), ui::kSoft, l.label.c_str(), col - u(c, 20));
        ui::para(c, c.f.body, m.px, ImVec2(x + col, y), tone_col(l.tone, ui::kInk), l.value.c_str(), m.w - col);
    }
    }
}
}

float panel_line_height(ui::Ctx& c, const PanelLine& l, float text_w, bool first) { return line_h(c, l, metrics_of(c, text_w), first); }

void panel_draw(ui::Ctx& c, const Panel& p, float x0, float y0, float x1, float y1, int* most) {
    if (most) *most = 0;
    if (p.title.empty() && p.lines.empty()) return;   // (nothing to say: no empty plate)
    ui::box(c, ImVec2(x0, y0), ImVec2(x1, y1));
    const float pad = u(c, space::kBoxSide), x = x0 + pad, top = y0 + u(c, space::kBoxTop), bottom = y1 - u(c, space::kBoxBottom);
    Metrics m = metrics_of(c, x1 - x0 - 2 * pad);
    m.col = fact_col(c, p, m);
    c.d->PushClipRect(ImVec2(x0, y0), ImVec2(x1, y1), true);
    float y = top;
    if (!p.title.empty()) {   // (wrapped, never cut)
        const float tpx = 24 * c.s;
        y += ui::para(c, c.f.strong, tpx, ImVec2(x, y), ui::kInkBright, p.title.c_str(), m.w) + u(c, space::kParaGap);
    }
    const int n = (int)p.lines.size();
    std::vector<float> h(n);
    float total = 0;
    for (int i = 0; i < n; i++) total += h[i] = line_h(c, p.lines[i], m, i == 0 && p.title.empty());
    std::vector<bool> skip(n, false);
    if (p.log)   // (a console: the oldest of its lines scroll off the top until the rest fits)
        for (int i = 0; i < n && total > bottom - y; i++)
            if (p.lines[i].kind == PanelLine::Log) skip[i] = true, total -= h[i];
    int last = n;   // (the first line from which every line after it fits: the furthest a scroll goes)
    for (float used = 0; last > 0 && used + h[last - 1] <= bottom - y; last--) used += h[last - 1];
    if (most) *most = last;
    const int from = p.log ? 0 : std::max(0, std::min(p.scroll, last));
    bool drawn = false;
    for (int i = from; i < n; i++) {
        if (skip[i]) continue;
        if (drawn && y + h[i] > bottom + 0.5f) break;   // (a line is drawn whole or not at all)
        draw_line(c, p.lines[i], m, x, y, i == 0 && p.title.empty());
        y += h[i], drawn = true;
    }
    c.d->PopClipRect();
}
}
