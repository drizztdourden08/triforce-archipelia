// Archipelia: the hint area a location belongs to, by OOTR's naming of locations (the Region grouping of the Tracker)
#pragma once
#include <string>

namespace ap::trk {
std::string area_of(const std::string& location_name);   // "Other" when the name follows no known area
}
