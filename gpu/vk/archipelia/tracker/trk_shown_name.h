// Archipelia: a location's name as the Tracker writes it. OOTRR keeps the N64 game's names, and a few of them tell of
// something the remake does not have. Only what is drawn goes through here: Loc::name stays the room's name everywhere else
#pragma once
#include <string>

namespace ap::trk {
const std::string& shown_name(const std::string& location_name);   // the name itself when the remake has nothing against it
}
