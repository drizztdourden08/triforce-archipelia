// Archipelia: the status callout drawn (ap_status_draw.h); every size is a space:: constant (ap_layout.h)
#include <algorithm>
#include "ap_status_draw.h"

namespace ap {
namespace {
struct Look {
    int r, g, b;
    char glyph;   // 'i', '!' or 'v' (a check)
};

Look look_of(Say say) {
    switch (say) {
    case Say::Good: return {130, 215, 120, 'v'};
    case Say::Warn: return {240, 190, 80, '!'};
    case Say::Bad: return {255, 140, 120, '!'};
    default: return {130, 175, 235, 'i'};
    }
}

float text_x(ui::Ctx& c) { return ui::lu(c, space::kStatusBar + space::kCardSide + 2 * space::kStatusIcon + space::kStatusGap); }

float text_w(ui::Ctx& c, float width) { return width - text_x(c) - ui::lu(c, space::kCardSide); }

/// The icon: a filled disc in the tone with a dark glyph (an i, a !, or a check) on it
void icon(ui::Ctx& c, const Look& k, ImVec2 m, float r) {
    const ImU32 ink = ui::rgba(24, 16, 8);
    c.d->AddCircleFilled(m, r, ui::rgba(k.r, k.g, k.b));
    if (k.glyph == 'v') {
        const ImVec2 p[3] = {ImVec2(m.x - r * 0.45f, m.y), ImVec2(m.x - r * 0.1f, m.y + r * 0.38f), ImVec2(m.x + r * 0.5f, m.y - r * 0.38f)};
        c.d->AddPolyline(p, 3, ink, 0, std::max(1.5f, r * 0.2f));
        return;
    }
    const float th = std::max(1.5f, r * 0.2f);
    if (k.glyph == '!') {
        c.d->AddLine(ImVec2(m.x, m.y - r * 0.5f), ImVec2(m.x, m.y + r * 0.1f), ink, th);
        c.d->AddCircleFilled(ImVec2(m.x, m.y + r * 0.45f), th * 0.7f, ink);
    } else {   // i
        c.d->AddCircleFilled(ImVec2(m.x, m.y - r * 0.45f), th * 0.7f, ink);
        c.d->AddLine(ImVec2(m.x, m.y - r * 0.1f), ImVec2(m.x, m.y + r * 0.5f), ink, th);
    }
}
}

float status_height(ui::Ctx& c, const char* text, float px, float width) {
    const float h = ui::para(c, c.f.body, px, ImVec2(0, 0), ui::kInkBright, text, text_w(c, width), false);
    return std::max(h, ui::lu(c, 2 * space::kStatusIcon)) + ui::lu(c, space::kCardTop + space::kCardBottom);
}

void status_draw(ui::Ctx& c, Say say, const char* text, float px, ImVec2 p, float width) {
    const Look k = look_of(say);
    const float h = status_height(c, text, px, width), round = ui::lu(c, space::kStatusRound), bar = ui::lu(c, space::kStatusBar);
    const ImVec2 b(p.x + width, p.y + h);
    c.d->AddRectFilled(p, b, ui::rgba(14, 10, 6, 190), round);
    c.d->AddRectFilled(p, b, ui::rgba(k.r, k.g, k.b, 36), round);
    c.d->AddRectFilled(p, ImVec2(p.x + bar, b.y), ui::rgba(k.r, k.g, k.b), round, ImDrawFlags_RoundCornersLeft);
    const float ir = ui::lu(c, space::kStatusIcon), top = p.y + ui::lu(c, space::kCardTop);
    icon(c, k, ImVec2(p.x + bar + ui::lu(c, space::kCardSide) + ir, top + std::max(ir, px * 0.55f)), ir);
    ui::para(c, c.f.body, px, ImVec2(p.x + text_x(c), top), ui::kInkBright, text, text_w(c, width));
}
}
