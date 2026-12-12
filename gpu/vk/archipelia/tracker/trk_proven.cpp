// Archipelia: the places the player has shown to have entered (see trk_proven.h)
#include "trk_proven.h"

namespace ap::trk {
namespace {
bool inside(const World& w, const Search& s, int age, const std::string& dungeon) {
    for (int r = 0; r < (int)w.region_dungeon.size(); r++)
        if (w.region_dungeon[r] == dungeon && s.reached(age, r)) return true;
    return false;
}

/// the one age that can have made the check at `loc`, kNoAge when none or both can
int age_of(const World& w, Search& s, int loc) {
    const std::string& dungeon = w.region_dungeon[w.loc_region[loc]];
    int found = kNoAge;
    for (int a = 0; a < 2; a++) {
        if (!s.loc_rule_holds(loc, a) || (!dungeon.empty() && !inside(w, s, a, dungeon))) continue;
        if (found != kNoAge) return kNoAge;
        found = a;
    }
    return found;
}
}

void reach_proven(const World& w, Search& s, const std::vector<int>& made) {
    for (bool more = true; more;) {   // (a place entered can open the rule of another made check)
        more = false;
        for (int l : made) {
            const int r = w.loc_region[l];
            if (s.reached(0, r) || s.reached(1, r)) continue;
            const int a = age_of(w, s, l);
            if (a == kNoAge) continue;
            s.enter(a, r);
            more = true;
        }
    }
}
}
