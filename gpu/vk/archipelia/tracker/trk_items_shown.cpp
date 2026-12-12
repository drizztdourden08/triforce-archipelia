// Archipelia: the items under the checks, shown or hidden (see trk_items_shown.h)
#include "trk_items_shown.h"
#include "../../vk_menu.h"

namespace ap::trk {
bool items_always() { return ::mkwvk::menu_tracker_items_get() != 0; }
void items_always_set(bool value) { ::mkwvk::menu_tracker_items_set(value ? 1 : 0); }

const Loc& as_shown(const Loc& l, bool shown, Loc& room) {
    if (shown || l.checked || l.access == Access::Checked || l.item.empty()) return l;
    room = l;
    room.item = "?", room.player.clear();
    room.own = true, room.our_game = false, room.progression = false;
    return room;
}
}
