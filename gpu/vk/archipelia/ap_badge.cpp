// Archipelia: the room's plate at the title (see ap_badge.h)
#include "ap_badge.h"
#include <algorithm>
#include <string>
#include "ap_service.h"

namespace ap {
namespace {
/// (the host says "title" while no save is loaded; "" before it has said anything of the room's seed)
bool at_title(const RoomInfo& r) { return r.game_state.empty() || r.game_state == "title"; }
}  // namespace

bool badge_showing() {
    const RoomInfo r = room_info();
    return r.joined && at_title(r);
}

void badge_draw(ui::Ctx& c) {
    const RoomInfo r = room_info();
    if (!r.joined || !at_title(r)) return;
    const std::string line = "Connected: " + (r.label.empty() ? std::string("the room") : r.label) + (r.slot.empty() ? "" : " as " + r.slot);
    const float s = c.s, px = 15 * s, pad = 14 * s, h = 34 * s, margin = 18 * s;
    std::string text;
    ui::fit_text(line.c_str(), c.f.body, px, c.w * 0.45f, &text);
    const float w = ui::size_of(c.f.body, px, text.c_str()).x + 2 * pad + 14 * s;
    const ImVec2 a(margin, c.h - margin - h), b(a.x + w, a.y + h);
    ui::plate(c, a, b, false);
    c.d->AddRect(a, b, ui::alpha(ui::kGoldHi, 0.7f), 0, 0, std::max(1.0f, 1.2f * s));
    c.d->AddCircleFilled(ImVec2(a.x + pad, (a.y + b.y) * 0.5f), 4 * s, ui::rgba(96, 200, 110));   // (the link is up)
    ui::text_mid(c, c.f.body, px, a.x + pad + 12 * s, (a.y + b.y) * 0.5f, ui::kInkBright, text.c_str());
}
}  // namespace ap
