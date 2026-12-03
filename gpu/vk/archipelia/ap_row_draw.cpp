// Archipelia: the row both pages draw (moved from ap_page_draw.cpp) and the text-entry overlay
#include <algorithm>
#include "ap_row_draw.h"
#include "ap_screens.h"

namespace ap {
float row_height(ui::Ctx& c, const Row& r, float gap, float width) {
    const float line = ui::lu(c, 112);
    if (r.kind == Row::Choice) return 2 * line + gap;
    if (r.kind == Row::Heading) return ui::lu(c, 76);
    if (r.kind == Row::Fact) return ui::lu(c, 84);
    if (r.kind != Row::Info) return line;
    const float px = ui::lu(c, 54 * ui::kType), w = width - 2 * ui::lu(c, 50);
    return std::max(line, ui::para(c, c.f.body, px, ImVec2(0, 0), ui::kSoft, r.label.c_str(), w, false) + ui::lu(c, 40));
}

void draw_row(ui::Ctx& c, const Row& r, ImVec2 a, ImVec2 b, bool sel) {
    const float s = c.s, px = ui::lu(c, 54 * ui::kType), mid = (a.y + b.y) * 0.5f, pad = ui::lu(c, 50);
    std::string t;
    if (r.kind == Row::Info) {   // (wrapped, never cut: row_height gave it the lines' height)
        const float w = b.x - a.x - 2 * pad, h = ui::para(c, c.f.body, px, ImVec2(0, 0), ui::kSoft, r.label.c_str(), w, false);
        ui::para(c, c.f.body, px, ImVec2(a.x + pad, mid - h * 0.5f), r.on ? ui::rgba(130, 215, 120) : ui::kSoft, r.label.c_str(), w);   // (on: the current value in an option's help)
        return;
    }
    if (r.kind == Row::Heading) {   // (a gold caption as the Randomizer's section header)
        ui::text_mid(c, c.f.strong, 22 * s, a.x + ui::lu(c, 30), mid, ui::kGoldHi, r.label.c_str());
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
    if (r.kind == Row::Choice) {   // (two rows tall: the label large, the value a description under it, a gold mark when chosen)
        ui::button(c, a, b, "", sel);
        const float dx = a.x + pad * 1.5f, w = b.x - dx - pad, cy = a.y + ui::lu(c, 56);
        const ImVec2 m(a.x + pad * 0.75f, cy);
        if (r.on) c.d->AddCircleFilled(m, ui::lu(c, 18), ui::kGoldHi);
        else c.d->AddCircle(m, ui::lu(c, 18), ui::kSoft, 0, 1.5f * s);
        ui::fit_text(r.label.c_str(), c.f.body, px, w, &t);
        ui::text_mid(c, c.f.body, px, dx, cy, ui::kInk, t.c_str());
        c.d->PushClipRect(a, b, true);
        ui::para(c, c.f.body, ui::lu(c, 40 * ui::kType), ImVec2(dx, a.y + ui::lu(c, 112)), ui::kSoft, r.value.c_str(), w);
        c.d->PopClipRect();
        return;
    }
    if (r.kind == Row::Button) {
        ui::button(c, a, b, r.value.empty() && !r.on ? r.label.c_str() : "", sel);   // (with a value or chosen: the label at the left)
        if (r.on) c.d->AddCircleFilled(ImVec2(a.x + pad * 0.75f, mid), ui::lu(c, 18), ui::kGoldHi);   // (the picked one: as a Choice's mark)
        if (r.place == Row::Action && (r.dim || r.danger))   // (a button that does nothing now: dark; one that ends a session: red)
            c.d->AddRectFilled(a, b, r.dim ? ui::rgba(12, 8, 4, 140) : ui::rgba(190, 40, 30, 90), ui::lu(c, 24));
        if (!r.value.empty() || r.on) {
            const float lx = a.x + (r.on ? pad * 1.5f : pad);
            ui::fit_text(r.label.c_str(), c.f.body, px, (b.x - a.x) * (r.value.empty() ? 0.9f : 0.5f) - pad, &t);
            ui::text_mid(c, c.f.body, px, lx, mid, r.on ? ui::kGoldHi : ui::kInk, t.c_str());
            if (r.value.empty()) return;
            ui::fit_text(r.value.c_str(), c.f.body, px * 0.7f, (b.x - a.x) * 0.45f - pad, &t);
            ui::text_mid_right(c, c.f.body, px * 0.7f, b.x - pad, mid, ui::kSoft, t.c_str());
        }
        return;
    }
    const ImVec2 va(a.x + (b.x - a.x) * 0.58f, a.y + 6 * s), vb(b.x - pad * 0.4f, b.y - 6 * s);
    ui::fit_text(r.label.c_str(), c.f.body, px, va.x - a.x - pad - ui::lu(c, 20), &t);   // (the label ends before the plate)
    ui::text_mid(c, c.f.body, px, a.x + pad, mid, r.dim ? ui::kSoft : ui::kInk, t.c_str());
    ui::value_plate(c, va, vb, r.kind == Row::Toggle && r.on);
    const std::string shown = r.kind == Row::Toggle ? (r.on ? "On" : "Off") : r.value.empty() ? "-" : r.value;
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
