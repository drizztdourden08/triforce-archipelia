// Archipelia: the row both pages draw (moved from ap_page_draw.cpp) and the text-entry overlay
#include <algorithm>
#include "ap_layout.h"
#include "ap_spinner.h"
#include "ap_row_draw.h"
#include "ap_screens.h"

namespace ap {
namespace {
constexpr float kMarkR = 18;   // (layout units) a radio mark's radius

/// A sub-step's text width: the row minus the mark's place and the side padding
float step_text_w(ui::Ctx& c, float width) { return width - 2 * ui::lu(c, space::kCardSide) - ui::lu(c, 2 * kMarkR + space::kMarkGap); }

/// The mark of a sub-step centred on m: a check (done), the spinner (in progress), a dim ring (waiting), a cross (failed)
void step_mark(ui::Ctx& c, Row::Mark mark, ImVec2 m, float r) {
    const float th = std::max(1.5f, r * 0.22f);
    switch (mark) {
    case Row::Done: {
        const ImVec2 p[3] = {ImVec2(m.x - r * 0.55f, m.y), ImVec2(m.x - r * 0.1f, m.y + r * 0.45f), ImVec2(m.x + r * 0.6f, m.y - r * 0.45f)};
        c.d->AddPolyline(p, 3, ui::rgba(130, 215, 120), 0, th);
        break;
    }
    case Row::Active: spinner_draw(c, m, r); break;
    case Row::Failed:
        c.d->AddLine(ImVec2(m.x - r * 0.5f, m.y - r * 0.5f), ImVec2(m.x + r * 0.5f, m.y + r * 0.5f), ui::rgba(255, 140, 120), th);
        c.d->AddLine(ImVec2(m.x - r * 0.5f, m.y + r * 0.5f), ImVec2(m.x + r * 0.5f, m.y - r * 0.5f), ui::rgba(255, 140, 120), th);
        break;
    default: c.d->AddCircle(m, r * 0.8f, ui::kDim, 0, th * 0.7f); break;
    }
}
}
float row_height(ui::Ctx& c, const Row& r, float gap, float width) {
    const float line = ui::lu(c, 112);
    if (r.kind == Row::Choice) {   // (padded all round: the label, a gap, the wrapped description; never under the mark's own height)
        const float px = ui::lu(c, 54 * ui::kType), dpx = ui::lu(c, 40 * ui::kType), side = ui::lu(c, space::kCardSide);
        const float dw = width - 2 * side - ui::lu(c, 2 * kMarkR + space::kMarkGap);
        const float text = px + ui::lu(c, space::kTitleGap) + ui::para(c, c.f.body, dpx, ImVec2(0, 0), ui::kSoft, r.value.c_str(), dw, false);
        return std::max(ui::lu(c, 2 * kMarkR) + 2 * ui::lu(c, space::kCardTop), text + ui::lu(c, space::kCardTop + space::kCardBottom));
    }
    if (r.kind == Row::Step) {   // (a sub-step: the label, and under it the reason it failed; each wrapped)
        const float px = ui::lu(c, 54 * ui::kType), vpad = ui::lu(c, space::kCardTop) * 0.6f, w = step_text_w(c, width);
        float h = ui::para(c, c.f.body, px, ImVec2(0, 0), ui::kInk, r.label.c_str(), w, false);
        if (!r.value.empty()) h += ui::lu(c, space::kTitleGap) * 0.5f + ui::para(c, c.f.body, px * 0.8f, ImVec2(0, 0), ui::kSoft, r.value.c_str(), w, false);
        return std::max(ui::lu(c, 2 * kMarkR) + 2 * vpad, h + 2 * vpad);
    }
    if (r.kind == Row::Heading) return ui::lu(c, space::kHeadAbove + space::kHeadBelow) + 22 * c.s;   // (air above, the caption's 22 points, air below)
    if (r.kind == Row::Status) return status_height(c, r.label.c_str(), ui::lu(c, 54 * ui::kType), width) + ui::lu(c, space::kParaGap);
    if (r.kind == Row::Fact) return ui::lu(c, 84);
    if (r.kind != Row::Info) return line;
    const float px = ui::lu(c, 54 * ui::kType), w = width - 2 * ui::lu(c, 50);
    return std::max(line, ui::para(c, c.f.body, px, ImVec2(0, 0), ui::kSoft, r.label.c_str(), w, false) + ui::lu(c, space::kParaGap));
}

void draw_row(ui::Ctx& c, const Row& r, ImVec2 a, ImVec2 b, bool sel) {
    const float s = c.s, px = ui::lu(c, 54 * ui::kType), mid = (a.y + b.y) * 0.5f, pad = ui::lu(c, 50);
    std::string t;
    if (r.kind == Row::Info) {   // (wrapped, never cut: row_height gave it the lines' height)
        const float w = b.x - a.x - 2 * pad, h = ui::para(c, c.f.body, px, ImVec2(0, 0), ui::kSoft, r.label.c_str(), w, false);
        ui::para(c, c.f.body, px, ImVec2(a.x + pad, mid - h * 0.5f), r.on ? ui::rgba(130, 215, 120) : ui::kSoft, r.label.c_str(), w);   // (on: the current value in an option's help)
        return;
    }
    if (r.kind == Row::Step) {
        const float side = ui::lu(c, space::kCardSide), mr = ui::lu(c, kMarkR), vpad = ui::lu(c, space::kCardTop) * 0.6f, w = step_text_w(c, b.x - a.x);
        const float dx = a.x + side + 2 * mr + ui::lu(c, space::kMarkGap);
        const ImU32 ink = r.mark == Row::Failed ? ui::rgba(255, 140, 120) : r.mark == Row::Waiting ? ui::kSoft : r.mark == Row::Active ? ui::kInkBright : ui::kInk;
        step_mark(c, r.mark, ImVec2(a.x + side + mr, a.y + vpad + px * 0.5f), mr);
        const float h = ui::para(c, c.f.body, px, ImVec2(dx, a.y + vpad), ink, r.label.c_str(), w);
        if (!r.value.empty())
            ui::para(c, c.f.body, px * 0.8f, ImVec2(dx, a.y + vpad + h + ui::lu(c, space::kTitleGap) * 0.5f), ui::rgba(255, 140, 120), r.value.c_str(), w);
        return;
    }
    if (r.kind == Row::Heading) {   // (a gold caption as the Randomizer's section header)
        ui::text_mid(c, c.f.strong, 22 * s, a.x + ui::lu(c, 30), a.y + ui::lu(c, space::kHeadAbove) + 11 * s, ui::kGoldHi, r.label.c_str());
        return;
    }
    if (r.kind == Row::Status) {   // (the callout over the row, the paragraph gap kept under it)
        status_draw(c, r.say, r.label.c_str(), px, a, b.x - a.x);
        return;
    }
    if (r.kind == Row::Fact) {   // (read only: a plate, the label soft at the left, the value at the right)
        ui::plate(c, a, b);
        ui::fit_text(r.label.c_str(), c.f.body, px, (b.x - a.x) * 0.35f, &t);
        ui::text_mid(c, c.f.body, px, a.x + pad, mid, ui::kSoft, t.c_str());
        ui::fit_text(r.value.c_str(), c.f.body, px, (b.x - a.x) * 0.6f - 2 * pad, &t);
        ui::text_mid_right(c, c.f.body, px, b.x - pad, mid, ui::kInk, t.c_str());
        return;
    }
    if (r.kind == Row::Choice) {   // (a card padded all round: the mark centred at the left, the label, a gap, the description)
        ui::button(c, a, b, "", sel);
        if (r.dim) c.d->AddRectFilled(a, b, ui::rgba(12, 8, 4, 70), ui::lu(c, 24));   // (a choice that cannot be used: a light veil under its text, which stays readable)
        const float side = ui::lu(c, space::kCardSide), mr = ui::lu(c, kMarkR), dpx = ui::lu(c, 40 * ui::kType);
        const float dx = a.x + side + 2 * mr + ui::lu(c, space::kMarkGap), w = b.x - dx - side;
        const ImVec2 m(a.x + side + mr, mid);
        if (r.on) c.d->AddCircleFilled(m, mr, ui::kGoldHi);
        else c.d->AddCircle(m, mr, r.dim ? ui::kDim : ui::kSoft, 0, 1.5f * s);
        const float ty = a.y + ui::lu(c, space::kCardTop);
        const float tag = r.dim ? ui::fit_text("Not available", c.f.body, dpx, w * 0.4f, &t) + ui::lu(c, space::kMarkGap) : 0;
        if (r.dim) ui::text(c, c.f.body, dpx, ImVec2(b.x - side - tag + ui::lu(c, space::kMarkGap), ty + (px - dpx) * 0.5f), ui::kGoldHi, t.c_str());   // (says why it is dim)
        ui::fit_text(r.label.c_str(), c.f.body, px, w - tag, &t);
        ui::text(c, c.f.body, px, ImVec2(dx, ty), r.dim ? ui::kSoft : ui::kInk, t.c_str());
        c.d->PushClipRect(a, b, true);
        ui::para(c, c.f.body, dpx, ImVec2(dx, ty + px + ui::lu(c, space::kTitleGap)), ui::kSoft, r.value.c_str(), w);
        c.d->PopClipRect();
        return;
    }
    if (r.kind == Row::Button) {
        const float side = ui::lu(c, space::kCardSide), mr = ui::lu(c, kMarkR), lead = side + 2 * mr + ui::lu(c, space::kMarkGap);   // (the mark's place)
        ui::button(c, a, b, r.value.empty() && !r.on ? r.label.c_str() : "", sel);   // (with a value or chosen: the label at the left)
        if (r.on) c.d->AddCircleFilled(ImVec2(a.x + side + mr, mid), mr, ui::kGoldHi);   // (the picked one: as a Choice's mark)
        if (r.dim || (r.place == Row::Action && r.danger))   // (a button that does nothing now, in either place: dark; an action that ends a session: red)
            c.d->AddRectFilled(a, b, r.dim ? ui::rgba(12, 8, 4, 140) : ui::rgba(190, 40, 30, 90), ui::lu(c, 24));
        if (!r.value.empty() || r.on) {
            const float lx = a.x + (r.on ? lead : pad);
            ui::fit_text(r.label.c_str(), c.f.body, px, (b.x - a.x) * (r.value.empty() ? 0.9f : 0.5f) - pad, &t);
            ui::text_mid(c, c.f.body, px, lx, mid, r.on ? ui::kGoldHi : ui::kInk, t.c_str());
            if (r.value.empty()) return;
            ui::fit_text(r.value.c_str(), c.f.body, px * 0.7f, (b.x - a.x) * 0.45f - pad, &t);
            ui::text_mid_right(c, c.f.body, px * 0.7f, b.x - pad, mid, ui::kSoft, t.c_str());
        }
        return;
    }
    const std::string shown = r.kind == Row::Toggle ? (r.on ? "On" : "Off") : r.value.empty() ? "-" : r.value;
    const float right = b.x - pad * 0.4f, need = ui::fit_text(shown.c_str(), c.f.body, px, 1e6f, &t) + 2 * pad;   // (the value's own width, padded)
    const float label_end = a.x + pad + ui::fit_text(r.label.c_str(), c.f.body, px, 1e6f, &t) + ui::lu(c, space::kLabelGap);
    const float va_x = std::min(std::max(label_end, std::min(a.x + (b.x - a.x) * 0.58f, right - need)), right - need);   // (the plate grows left for a long value, keeps the label's gap; a label too long for both is cut instead)
    const ImVec2 va(va_x, a.y + 6 * s), vb(right, b.y - 6 * s);
    ui::fit_text(r.label.c_str(), c.f.body, px, va.x - a.x - pad - ui::lu(c, space::kLabelGap), &t);   // (the label ends before the plate)
    ui::text_mid(c, c.f.body, px, a.x + pad, mid, r.dim ? ui::kSoft : ui::kInk, t.c_str());
    ui::value_plate(c, va, vb, r.kind == Row::Toggle && r.on);
    ui::fit_text(shown.c_str(), c.f.body, px, vb.x - va.x - 2 * pad * 0.5f, &t);
    ui::text_mid_centre(c, c.f.body, px, (va.x + vb.x) * 0.5f, mid, r.kind == Row::Toggle && r.on ? ui::kValueOnInk : ui::kInk, t.c_str());
    if (sel) ui::glow(c, va, vb);
}

void draw_edit(ui::Ctx& c, const Edit& e, const Kbd& kb) {
    text_field_set(edit_shown(e));
    if (kb.open && host() && host()->keyboard_draw) {
        Kbd k = kb;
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
