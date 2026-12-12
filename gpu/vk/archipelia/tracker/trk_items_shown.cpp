// Archipelia: the items under the checks, shown or hidden (see trk_items_shown.h)
#include "trk_items_shown.h"
#include "../../vk_menu.h"

namespace ap::trk {
bool items_always() { return ::mkwvk::menu_tracker_items_get() != 0; }
void items_always_set(bool value) { ::mkwvk::menu_tracker_items_set(value ? 1 : 0); }

const Loc& as_shown(const Loc& l, bool shown, Loc& masked) {
    if (shown || l.hinted || l.checked || l.access == Access::Checked || l.item.empty()) return l;
    masked = l;
    masked.item = "?", masked.player.clear();
    masked.own = true, masked.our_game = false, masked.progression = false;
    return masked;
}
}
