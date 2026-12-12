// Archipelia: the room's plate at the title (see ap_badge.h)
#include "ap_badge.h"
#include <algorithm>
#include <string>
#include "ap_service.h"

namespace ap {
namespace {
/// (the host says "title" while no save is loaded; "" before it has said anything of the room's seed)
bool at_title(const RoomInfo& r) { return r.game_state.empty() || r.game_state == "title"; }
/// (Archipelia, I-94: a save of another seed is in play: its toast comes while the game is still loading and is gone before
/// the play shows, so the plate stands for as long as that save is played)
bool foreign(const RoomInfo& r) { return r.game_state == "foreign"; }
/// (the room is not connected now: said at the title and over the play, for as long as it lasts)
bool offline(const RoomInfo& r) { return r.link_lost || r.failed; }

std::string line_of(const RoomInfo& r) {
    if (r.failed) return "Not connected to the room: see the Archipelia tab";
    if (r.link_lost) return "Connection to the room lost. Trying again";
    if (foreign(r)) return "This save is not this room's: its checks are not sent";
    return "Connected: " + (r.label.empty() ? std::string("the room") : r.label) + (r.slot.empty() ? "" : " as " + r.slot);
}
}  // namespace

bool badge_showing() {
    const RoomInfo r = room_info();
    return r.joined && (at_title(r) || foreign(r) || offline(r));
}

void badge_draw(ui::Ctx& c) {
    const RoomInfo r = room_info();
    const bool bad = foreign(r) || offline(r);
    if (!r.joined || (!at_title(r) && !bad)) return;
    const std::string line = line_of(r);
    const float s = c.s, px = 15 * s, pad = 14 * s, h = 34 * s, margin = 18 * s;
    std::string text;
    ui::fit_text(line.c_str(), c.f.body, px, c.w * 0.45f, &text);
    const float w = ui::size_of(c.f.body, px, text.c_str()).x + 2 * pad + 14 * s;
    const ImVec2 a(margin, c.h - margin - h), b(a.x + w, a.y + h);
    ui::plate(c, a, b, false);
    c.d->AddRect(a, b, ui::alpha(ui::kGoldHi, 0.7f), 0, 0, std::max(1.0f, 1.2f * s));
    c.d->AddCircleFilled(ImVec2(a.x + pad, (a.y + b.y) * 0.5f), 4 * s, bad ? ui::rgba(214, 72, 64) : ui::rgba(96, 200, 110));   // (the link is up; red: nothing is sent now)
    ui::text_mid(c, c.f.body, px, a.x + pad + 12 * s, (a.y + b.y) * 0.5f, ui::kInkBright, text.c_str());
}
}  // namespace ap
