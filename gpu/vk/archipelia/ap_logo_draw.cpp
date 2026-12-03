// Archipelia: the logo's drawing (see ap_logo_draw.h). Its SVG's numbers: an 886-unit box whose origin is (180.842, 167.842).
#include "ap_logo_draw.h"
#include <algorithm>
#include <cmath>

namespace ap {
namespace {
constexpr float kBox = 886, kOx = 180.842f, kOy = 167.842f;
struct Disc { float x, y, r; };
constexpr Disc kRing[7] = {{644.3f, 332.0f, 103.3f}, {369.6f, 433.9f, 60.2f}, {297.6f, 657.9f, 46.9f}, {419.2f, 859.4f, 75.9f},
                           {679.6f, 931.9f, 61.3f}, {908.2f, 776.3f, 86.9f}, {902.3f, 497.4f, 72.1f}};
constexpr float kBar = 11.5f, kOutline = 22;   // (a bar's width; the outline's reach past a disc, and past a bar's each side)

/// A red prohibition sign of radius `r` round `at`, on a light ring so it reads on a grey card
void refused_badge(ui::Ctx& c, ImVec2 at, float r) {
    const ImU32 red = ui::rgba(224, 36, 36), light = ui::rgba(236, 236, 240);
    const float w = std::max(2.0f, r * 0.3f), d = (r - w * 0.5f) * 0.7071f;
    c.d->AddCircle(at, r - w * 0.5f, light, 32, w + std::max(2.0f, r * 0.2f));
    c.d->AddCircle(at, r - w * 0.5f, red, 32, w);
    c.d->AddLine(ImVec2(at.x - d, at.y - d), ImVec2(at.x + d, at.y + d), red, w);
}
}  // namespace

float logo_reach(float size) {
    float reach = 0;   // (the drawing's widest point from its middle, its outline included)
    for (const Disc& d : kRing) reach = std::max(reach, std::abs(d.x - kOx - kBox / 2) + d.r + kOutline);
    return reach * size / kBox;
}

void logo_draw(ui::Ctx& c, ImVec2 centre, float size, bool refused) {
    const float k = size / kBox;
    const auto at = [&](const Disc& d) { return ImVec2(centre.x + (d.x - kOx - kBox / 2) * k, centre.y + (d.y - kOy - kBox / 2) * k); };
    const ImU32 light = ui::rgba(236, 236, 240), dark = ui::rgba(59, 42, 122), big = ui::rgba(124, 77, 255);
    for (int pass = 0; pass < 2; pass++) {   // (the outline's whole shape first, then the fills over it)
        const float grow = pass ? 0.0f : kOutline;
        for (int i = 0; i < 7; i++) {
            const Disc &a = kRing[i], &b = kRing[(i + 1) % 7];
            c.d->AddLine(at(a), at(b), pass ? dark : light, std::max(1.0f, (kBar + 2 * grow) * k));
        }
        for (int i = 0; i < 7; i++) c.d->AddCircleFilled(at(kRing[i]), (kRing[i].r + grow) * k, pass ? (i ? dark : big) : light, 24);
    }
    if (refused) refused_badge(c, ImVec2(centre.x - logo_reach(size) - size * 0.32f, centre.y), size * 0.22f);   // (beside the logo: it hides none of it)
}
}  // namespace ap
