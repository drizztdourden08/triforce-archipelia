// Archipelia: the Randomizer page's snapshot from the schema, OOTRR's menu and the values (pure; the make state is the caller's)
#pragma once
#include <vector>
#include "rando_menu.h"
#include "rando_schema.h"
#include "rando_view.h"

namespace ap::rando {
/// Whether a setting can be edited now: Open, Held (dimmed at its held value; also a setting this release cannot apply) or Hidden.
/// `eff` is effective(values).
view::Avail avail_of(const Setting& st, const json& eff);

/// loaded = true; pages (the hidden Debug page left out, a setting the schema lacks or marks legacy left out), presets, and the
/// preset the values match ("" Custom). Hidden/Held/Open from the dependencies; Held too for a setting this release cannot apply.
view::Snapshot build_snapshot(const Schema& s, const std::vector<MenuPage>& menu, const json& values);
}
