// Archipelia: whether the Tracker page says which item is under a check (docs/archipelia/tracker.md, Hidden items): hidden unless
// the player holds the button or keeps them shown (triforce_options.ini tracker_always_show_items, off by default)
#pragma once
#include "trk_types.h"

namespace ap::trk {
bool items_always();                 // the saved option
void items_always_set(bool value);   // saved at once
/// l as the page shows it: itself when shown is true, the check is hinted (a hint reveals it for good) or the check is made (its item is known by then), else a copy in `masked`
/// with nothing of the item left: its name "?", no icon, no player, not a progress item's plate
const Loc& as_shown(const Loc& l, bool shown, Loc& masked);
}
