// Archipelia: the row both pages draw (moved from ap_page_draw.cpp) and the text-entry overlay
#include "ap_row_draw.h"
#include "ap_screens.h"

namespace ap {
void draw_row(ui::Ctx& c, const Row& r, ImVec2 a, ImVec2 b, bool sel) {
    const float s = c.s, px = ui::lu(c, 54 * ui::kType), mid = (a.y + b.y) * 0.5f, pad = ui::lu(c, 50);
    std::string t;
    if (r.kind == Row::Info) {
        ui::fit_text(r.label.c_str(), c.f.body, px, b.x - a.x - 2 * pad, &t);
        ui::text_mid(c, c.f.body, px, a.x + pad, mid, ui::kSoft, t.c_str());
        return;
    }
    if (r.kind == Row::Button) {
        ui::button(c, a, b, r.value.empty() ? r.label.c_str() : "", sel);   // (with a value: the label at the left, the value at the right)
        if (r.place == Row::Action && (r.dim || r.danger))   // (a button that does nothing now: dark; one that ends a session: red)
            c.d->AddRectFilled(a, b, r.dim ? ui::rgba(12, 8, 4, 140) : ui::rgba(190, 40, 30, 90), ui::lu(c, 24));
        if (!r.value.empty()) {
            ui::fit_text(r.label.c_str(), c.f.body, px, (b.x - a.x) * 0.5f - pad, &t);
            ui::text_mid(c, c.f.body, px, a.x + pad, mid, ui::kInk, t.c_str());
            ui::fit_text(r.value.c_str(), c.f.body, px * 0.7f, (b.x - a.x) * 0.45f - pad, &t);
            ui::text_mid_right(c, c.f.body, px * 0.7f, b.x - pad, mid, ui::kSoft, t.c_str());
        }
        return;
    }
    ui::text_mid(c, c.f.body, px, a.x + pad, mid, r.dim ? ui::kSoft : ui::kInk, r.label.c_str());
    const ImVec2 va(a.x + (b.x - a.x) * 0.52f, a.y + 6 * s), vb(b.x - pad * 0.4f, b.y - 6 * s);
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
