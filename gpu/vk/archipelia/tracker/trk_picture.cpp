// Archipelia: a card's big picture (docs/archipelia/tracker.md, Cards): the item's own icon from the game's files; where the
// game has none, its location kind's; else an emblem drawn with the UI's helpers: a diamond with the item's first letter, or
// a question mark when the item is not known. Only the cards on screen draw, so only they ask for icons
#include <string>
#include "trk_icon_names.h"
#include "trk_icons.h"
#include "trk_page_state.h"

namespace ap::trk {
namespace {
constexpr int kCardIcon = 256;   // (px: see trk_icons.cpp)

/// the first character of the item's name, upper case when a letter; "?" when it is not known
std::string initial(const std::string& item) {
    if (item.empty()) return "?";
    size_t n = 1;
    while (n < item.size() && ((unsigned char)item[n] & 0xC0) == 0x80) n++;
    std::string g = item.substr(0, n);
    if (n == 1 && g[0] >= 'a' && g[0] <= 'z') g[0] = (char)(g[0] - 'a' + 'A');
    return g;
}

void emblem(ui::Ctx& c, const Loc& l, ImVec2 a, ImVec2 b, ImU32 ink) {
    const ImVec2 m((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
    const float r = (b.x - a.x) * 0.42f;
    c.d->AddQuad(ImVec2(m.x, m.y - r), ImVec2(m.x + r, m.y), ImVec2(m.x, m.y + r), ImVec2(m.x - r, m.y), ink, ui::lu(c, 7));
    ui::text_mid_centre(c, c.f.strong, r * 1.1f, m.x, m.y, ink, initial(l.item).c_str());
}
}

void picture(ui::Ctx& c, const Loc& l, ImVec2 a, ImVec2 b, bool dim, ImU32 ink) {
    const char* names[2] = {l.our_game && !l.item.empty() ? item_icon(l.item) : nullptr, location_icon(l.name)};
    for (const char* name : names) {
        if (!name) continue;
        if (const ui::Art* t = icon(name, kCardIcon)) {
            ui::image(c, t, a, b, ui::alpha(IM_COL32_WHITE, dim ? 0.45f : 1.0f));
            return;
        }
        if (!icon_gone(name, kCardIcon)) return;   // (still being read: the picture comes in a frame or two)
    }
    emblem(c, l, a, b, dim ? ui::alpha(ink, 0.6f) : ink);
}
}
