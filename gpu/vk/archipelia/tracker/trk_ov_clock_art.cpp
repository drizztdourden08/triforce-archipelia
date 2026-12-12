// Archipelia: the clocks' small signs (see trk_ov_clock_art.h)
#include "trk_ov_clock_art.h"
#include <algorithm>
#include <cmath>

namespace ap::trk::ov {
namespace {
const ImU32 kEdge = IM_COL32(0, 0, 0, 170), kPale = IM_COL32(236, 238, 248, 255);
constexpr float kPi = 3.14159265f;

ImVec2 at(ImVec2 mid, float angle, float r) { return ImVec2(mid.x + std::sin(angle) * r, mid.y - std::cos(angle) * r); }   // (angle from twelve o'clock, clockwise)
}

void draw_sky_sign(const Pen& p, ImVec2 mid, float side, bool day) {
    ImDrawList* d = p.c->d;
    const float line = std::max(1.0f, side * 0.1f);
    if (day) {
        const float r = side * 0.24f;
        for (int i = 0; i < 8; i++) {
            const float a = i * kPi / 4;
            d->AddLine(at(mid, a, r + side * 0.1f), at(mid, a, side * 0.48f), kEdge, line * 2.2f);
            d->AddLine(at(mid, a, r + side * 0.1f), at(mid, a, side * 0.48f), ui::kGoldHi, line);
        }
        d->AddCircleFilled(mid, r + line, kEdge, 24);
        d->AddCircleFilled(mid, r, ui::kGoldHi, 24);
        return;
    }
    const float r = side * 0.34f;   // (a crescent: a thick arc of the circle, open to the right)
    const auto arc = [&](float width, ImU32 col) {
        d->PathArcTo(mid, r, kPi * 0.45f, kPi * 1.55f, 20);
        d->PathStroke(col, 0, width);
    };
    arc(side * 0.44f, kEdge);
    arc(side * 0.28f, kPale);
}

void draw_face_sign(const Pen& p, ImVec2 mid, float side, int minutes) {
    ImDrawList* d = p.c->d;
    const float r = side * 0.46f, line = std::max(1.0f, side * 0.1f);
    const float hour = (minutes % 720) / 720.0f * 2 * kPi, minute = (minutes % 60) / 60.0f * 2 * kPi;
    d->AddCircleFilled(mid, r + line, kEdge, 28);
    d->AddCircle(mid, r, kPale, 28, line * 1.3f);
    d->AddLine(mid, at(mid, hour, r * 0.5f), kEdge, line * 2.2f);
    d->AddLine(mid, at(mid, minute, r * 0.8f), kEdge, line * 2.2f);
    d->AddLine(mid, at(mid, hour, r * 0.5f), kPale, line * 1.2f);
    d->AddLine(mid, at(mid, minute, r * 0.8f), kPale, line);
}
}
