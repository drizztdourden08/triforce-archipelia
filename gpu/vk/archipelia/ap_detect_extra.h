// Archipelia: detect flags the OOTRR world does not give. The world is never patched; this table fills the locations its
// slot_data leaves without a usable entry, and adds a flag to an entry whose own flag is set on only some branches
// (see ap_detect_extra.cpp for each flag and how sure it is).
#pragma once
#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <vector>
#include "ap_slotdata.h"

namespace ap {
// For each table location the room lists (found by its name among `room_ids`): add its flag as a new entry when
// `sd.detect` lacks one, or to the existing entry when the table marks it `also`, unless that flag already belongs to a
// detect entry. Returns how many flags were added.
int add_extra_detect(SlotData& sd, const std::set<int64_t>& room_ids, const std::function<std::string(int64_t)>& location_name);
// The table's flag of a cow or scrub among `flags` (setting it marks that check done), empty when none.
std::string extra_mark_flag(const std::vector<std::string>& flags);
}
