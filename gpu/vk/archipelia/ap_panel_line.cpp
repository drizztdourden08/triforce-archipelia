// Archipelia: the panel's lines measured and drawn: a gold caption, a section caption, a fact (label, value on one column), a paragraph,
// a plated entry, a console line, a status callout, an option block (name, value, definition). Every gap is a space:: constant
// (ap_layout.h); heights come from the real wrapped lines
#include <algorithm>
#include "ap_layout.h"
#include "ap_panel_line.h"
#include "ap_pick_mark.h"
#include "ap_spinner.h"
#include "ap_status_draw.h"

namespace ap {
namespace {
using Tone = PanelLine::Tone;
using M = PanelMetrics;

ImU32 tone_col(Tone t, ImU32 normal) {
    switch (t) {
    case PanelLine::Good: return ui::rgba(130, 215, 120);
    case PanelLine::Wait: return ui::kGoldHi;
    case PanelLine::Bad: return ui::rgba(255, 140, 120);
    default: return normal;
    }
}

Say say_of(Tone t) { return t == PanelLine::Good ? Say::Good : t == PanelLine::Wait ? Say::Warn : t == PanelLine::Bad ? Say::Bad : Say::Info; }

float u(ui::Ctx& c, float units) { return ui::lu(c, units); }

/// A card's inner text width: the plate minus its side padding
float inner_w(ui::Ctx& c, const M& m) { return m.w - 2 * u(c, space::kCardSide); }

/// An Item's plate: a value that fits beside its label stays on that line (right-aligned); a longer one goes under the label
/// across the card's inner width, a gap under the title. h: the plate's height (padding top and bottom included)
struct ItemBox {
    bool beside;
    float h;
};

/// The room a waiting Item's spinner takes before its value (a line that waits shows the spinner)
float wait_w(ui::Ctx& c, const PanelLine& l, const M& m) { return l.tone == PanelLine::Wait ? m.px * 0.8f + u(c, space::kMarkGap) * 0.5f : 0; }

/// The check's column at an Item's left (an entry of a list of values), 0 for any other Item
float pick_w(ui::Ctx& c, const PanelLine& l, const M& m) { return l.pick == PanelLine::NoPick ? 0 : pick_room(c, m.px); }

ItemBox item_box(ui::Ctx& c, const PanelLine& l, const M& m) {
    const float inner = inner_w(c, m) - pick_w(c, l, m), pads = u(c, space::kCardTop + space::kCardBottom);
    const float lw = ui::size_of(c.f.body, m.px, l.label.c_str()).x, vw = ui::size_of(c.f.body, m.px, l.value.c_str()).x + wait_w(c, l, m);
    if (l.value.empty() || lw + vw + u(c, 40) <= inner) return {true, pads + m.px};
    const float vh = ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kSoft, l.value.c_str(), inner, false);
    return {false, pads + m.px + u(c, space::kTitleGap) + vh};
}

/// An option block: the name at the left, the value at the right edge (a long one in a column of at most half the width, wrapped),
/// the definition under both across the full width
struct OptionBox {
    bool right;        // the value is one line, right-aligned
    float vc, vw;      // the value's column width, its one-line width
    float name_w, head, note_h;
};

OptionBox option_box(ui::Ctx& c, const PanelLine& l, const M& m) {
    OptionBox o;
    o.vw = ui::size_of(c.f.body, m.px, l.value.c_str()).x;
    o.right = o.vw <= m.w * 0.5f;
    o.vc = o.right ? o.vw : m.w * 0.5f;
    o.name_w = m.w - o.vc - u(c, 2 * space::kFactGap);
    const float nh = ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kInkBright, l.label.c_str(), o.name_w, false);
    const float vh = o.right ? m.px : ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kInk, l.value.c_str(), o.vc, false);
    o.head = std::max(nh, vh);
    o.note_h = l.note.empty() ? 0 : u(c, space::kOptionTip) + ui::para(c, c.f.body, m.small, ImVec2(0, 0), ui::kSoft, l.note.c_str(), m.w, false);
    return o;
}
}

PanelMetrics panel_metrics(ui::Ctx& c, float width) { return {u(c, 44 * ui::kType), u(c, 36 * ui::kType), width, width * 0.42f}; }

float panel_fact_col(ui::Ctx& c, const Panel& p, const M& m) {
    float widest = 0;
    bool any = false;
    for (const PanelLine& l : p.lines)
        if (l.kind == PanelLine::Fact) any = true, widest = std::max(widest, ui::size_of(c.f.body, m.px, l.value.c_str()).x);
    if (!any) return m.col;
    return m.w - std::min(widest + u(c, space::kFactGap) * 2, m.w * 0.55f);
}

float panel_line_h(ui::Ctx& c, const PanelLine& l, const M& m, bool first) {
    switch (l.kind) {
    case PanelLine::Heading: return (first ? 0 : u(c, space::kHeadAbove)) + m.px + u(c, space::kHeadBelow);
    case PanelLine::Text: return ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kInk, l.label.c_str(), m.w, false) + u(c, space::kParaGap);
    case PanelLine::Section: return (first ? 0 : u(c, space::kSectionAbove)) + m.px * 0.9f + u(c, space::kSectionBelow);
    case PanelLine::Item: return item_box(c, l, m).h + u(c, space::kCardGap);
    case PanelLine::Status: return status_height(c, l.label.c_str(), m.px, m.w) + u(c, space::kParaGap);
    case PanelLine::Option: {
        const OptionBox o = option_box(c, l, m);
        return o.head + o.note_h + u(c, space::kOptionGap);
    }
    case PanelLine::Log: return ui::para(c, c.f.body, m.small, ImVec2(0, 0), ui::kSoft, l.label.c_str(), m.w, false) + m.small * 0.35f;
    default: {   // Fact: the label and the value each wrapped in their column (never cut), the taller sets the height
        const float lh = ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kSoft, l.label.c_str(), m.col - u(c, 20), false);
        return std::max(lh, ui::para(c, c.f.body, m.px, ImVec2(0, 0), ui::kInk, l.value.c_str(), m.w - m.col, false)) + u(c, space::kFactGap);
    }
    }
}

void panel_line_draw(ui::Ctx& c, const PanelLine& l, const M& m, float x, float y, bool first) {
    std::string t;
    switch (l.kind) {
    case PanelLine::Heading:
        ui::text(c, c.f.strong, m.px, ImVec2(x, y + (first ? 0 : u(c, space::kHeadAbove))), ui::kGoldHi, l.label.c_str());
        break;
    case PanelLine::Section:
        ui::text(c, c.f.strong, m.px * 0.9f, ImVec2(x, y + (first ? 0 : u(c, space::kSectionAbove))), ui::kInkBright, l.label.c_str());
        break;
    case PanelLine::Text:
        ui::para(c, c.f.body, m.px, ImVec2(x, y), tone_col(l.tone, ui::kInk), l.label.c_str(), m.w);
        break;
    case PanelLine::Status:
        status_draw(c, say_of(l.tone), l.label.c_str(), m.px, ImVec2(x, y), m.w);
        break;
    case PanelLine::Option: {
        const OptionBox o = option_box(c, l, m);
        ui::para(c, c.f.body, m.px, ImVec2(x, y), ui::kInkBright, l.label.c_str(), o.name_w);
        const ImU32 vcol = tone_col(l.tone, ui::kInk);
        if (o.right) ui::text(c, c.f.body, m.px, ImVec2(x + m.w - o.vw, y), vcol, l.value.c_str());
        else ui::para(c, c.f.body, m.px, ImVec2(x + m.w - o.vc, y), vcol, l.value.c_str(), o.vc);
        if (o.note_h > 0) ui::para(c, c.f.body, m.small, ImVec2(x, y + o.head + u(c, space::kOptionTip)), ui::kSoft, l.note.c_str(), m.w);
        break;
    }
    case PanelLine::Item: {
        const ItemBox box = item_box(c, l, m);
        const float side = u(c, space::kCardSide), lead = pick_w(c, l, m), inner = m.w - 2 * side - lead, top = y + u(c, space::kCardTop);
        const float tx = x + side + lead;   // (the text's left edge: after the check's column in a list of values)
        ui::plate(c, ImVec2(x, y), ImVec2(x + m.w, y + box.h));
        if (l.pick == PanelLine::Picked) pick_mark(c, x + side, top, m.px, tone_col(PanelLine::Good, ui::kInk));
        if (box.beside) {   // (the value keeps what it needs; the label gets the rest)
            const float sw = wait_w(c, l, m), vw = ui::size_of(c.f.body, m.px, l.value.c_str()).x + sw;
            if (sw > 0) spinner_draw(c, ImVec2(x + m.w - side - vw + m.px * 0.4f, top + m.px * 0.5f), m.px * 0.34f);
            ui::fit_text(l.label.c_str(), c.f.body, m.px, inner - vw - u(c, 40), &t);
            ui::text(c, c.f.body, m.px, ImVec2(tx, top), ui::kInk, t.c_str());
            ui::text(c, c.f.body, m.px, ImVec2(x + m.w - side - vw + sw, top), tone_col(l.tone, ui::kSoft), l.value.c_str());
        } else {
            ui::fit_text(l.label.c_str(), c.f.body, m.px, inner, &t);
            ui::text(c, c.f.body, m.px, ImVec2(tx, top), ui::kInk, t.c_str());
            ui::para(c, c.f.body, m.px, ImVec2(tx, top + m.px + u(c, space::kTitleGap)), tone_col(l.tone, ui::kSoft), l.value.c_str(), inner);
        }
        break;
    }
    case PanelLine::Log:
        ui::para(c, c.f.body, m.small, ImVec2(x, y), tone_col(l.tone, ui::kSoft), l.label.c_str(), m.w);
        break;
    default: {   // Fact: the values on one column at the right
        ui::para(c, c.f.body, m.px, ImVec2(x, y), ui::kSoft, l.label.c_str(), m.col - u(c, 20));
        ui::para(c, c.f.body, m.px, ImVec2(x + m.col, y), tone_col(l.tone, ui::kInk), l.value.c_str(), m.w - m.col);
    }
    }
}
}
