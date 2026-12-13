// Archipelia: the locations whose N64 name is wrong in the remake (see trk_shown_name.h; docs/archipelia/tracker.md, Shown names)
#include "trk_shown_name.h"
#include <map>

namespace ap::trk {
const std::string& shown_name(const std::string& location_name) {
    static const std::map<std::string, std::string> kShown = {
        // (a hole to crawl through, in the water channel Zelda's Lullaby drains)
        {"Bottom of the Well Front Center Bombable Chest", "Bottom of the Well Front Center Crawlspace Chest"},
        // (behind a wall that is not there, as the Lens of Truth shows)
        {"Bottom of the Well Back Left Bombable Chest", "Bottom of the Well Back Left Fake Wall Chest"},
    };
    const auto it = kShown.find(location_name);
    return it == kShown.end() ? location_name : it->second;
}
}
