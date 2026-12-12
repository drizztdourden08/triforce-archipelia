// Archipelia: detect entries the OOTRR world does not give. The world is never patched; this table fills only the
// locations its slot_data leaves without a usable entry (see ap_detect_extra.cpp for each flag and how sure it is).
#pragma once
#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include "ap_slotdata.h"

namespace ap {
// For each table location the room lists (found by its name among `room_ids`) and `sd.detect` lacks: add its flag,
// unless that flag already belongs to another detect entry. Returns how many entries were added.
int add_extra_detect(SlotData& sd, const std::set<int64_t>& room_ids, const std::function<std::string(int64_t)>& location_name);
}
