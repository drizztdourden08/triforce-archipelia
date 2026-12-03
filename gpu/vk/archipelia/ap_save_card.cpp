// Archipelia: a save card's room text and logo (see ap_save_card.h).
#include "ap_save_card.h"
#include "ap_logo_draw.h"
#include "ap_saves.h"

namespace ap {
void save_card_text(ui::Ctx& c, int file, float left, float right, float bottom, float px) {
    const std::string room = save_room(file), seed = save_seed(file);
    if (seed.empty() && room.empty()) return;
    c.d->PushClipRect(ImVec2(left, bottom - px * 2.2f), ImVec2(right + px, bottom + px), true);
    if (!seed.empty()) ui::text_mid_right(c, c.f.body, px, right, bottom, ui::kSoft, seed.c_str());
    if (!room.empty()) ui::text_mid_right(c, c.f.body, px, right, bottom - px * 1.15f, ui::kInkBright, room.c_str());
    c.d->PopClipRect();
}

void save_card_logo(ui::Ctx& c, int file, ImVec2 right_mid, float size) {
    const bool refused = save_blocked(file);
    if (refused || save_bound(file)) logo_draw(c, ImVec2(right_mid.x - logo_reach(size), right_mid.y), size, refused);
}
}  // namespace ap
