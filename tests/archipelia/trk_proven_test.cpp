// Test of reach_proven (gpu/vk/archipelia/tracker/trk_proven.h) on a small world; run by tests/test_trk_proven.py
#include <cstdio>
#include "tracker/trk_proven.h"

using namespace ap::trk;
namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) failures++, std::printf("FAIL: %s\n", what);
}

// Field (root) - adult only -> Temple Lobby - Strength -> Temple Hall - Key -> Temple Vault; Field - Strength -> Ledge
const char* kBundle = R"({"format":"ootrr-ap-bundle","free":[],"fixed":[],"world":{
"items":[{"name":"Strength","adv":true},{"name":"Key","adv":true}],
"regions":[{"name":"Field","dungeon":null,"exits":[0,3],"locs":[]},{"name":"Temple Lobby","dungeon":"Temple","exits":[1],"locs":[0]},
 {"name":"Temple Hall","dungeon":"Temple","exits":[2],"locs":[1,2]},{"name":"Temple Vault","dungeon":"Temple","exits":[],"locs":[3]},
 {"name":"Ledge","dungeon":null,"exits":[],"locs":[4,5]}],
"exits":[{"from":0,"to":1,"rule":["ageis","adult"]},{"from":1,"to":2,"rule":["h",0,1]},{"from":2,"to":3,"rule":["h",1,1]},
 {"from":0,"to":4,"rule":["h",0,1]}],
"locs":[{"name":"Lobby Chest","region":1,"rule":true},{"name":"Hall Chest","region":2,"rule":true},
 {"name":"Hall Child Chest","region":2,"rule":["ageis","child"]},{"name":"Vault Chest","region":3,"rule":true},
 {"name":"Ledge Chest","region":4,"rule":true},{"name":"Ledge Child Chest","region":4,"rule":["ageis","child"]}],
"goal":true,"start":[],"root":0,"real":[]}})";
enum { Lobby, Hall, HallChild, Vault, Ledge, LedgeChild };
}

int main() {
    Bundle b;
    std::string error;
    if (!parse_bundle(nlohmann::json::parse(kBundle), b, error)) return std::printf("FAIL: %s\n", error.c_str()), 1;
    const auto after = [&](const std::vector<int>& made, const std::vector<std::pair<int, int>>& held) {
        Search s = explore(b.world, b.fixed, held);
        reach_proven(b.world, s, made);
        return s;
    };
    Search none = after({Lobby}, {});
    check(none.loc_access(Lobby) && !none.loc_access(Hall), "a check the logic reaches shows nothing more");
    Search hall = after({Hall}, {});
    check(hall.loc_access(Hall), "a check made in the hall enters the hall");
    check(!hall.loc_access(HallChild), "only at the age that is in the temple");
    check(!hall.loc_access(Vault), "the vault still needs its key");
    Search key = after({Hall}, {{1, 1}});
    check(key.loc_access(Vault), "with the key the vault opens from the hall");
    Search both = after({Ledge}, {});
    check(!both.loc_access(LedgeChild) && !both.loc_access(Ledge), "either age could have made it: nothing is taken as shown");
    Search child = after({Ledge, LedgeChild}, {});
    check(child.loc_access(Ledge) && child.reached(1, 4) && !child.reached(0, 4), "a child's check enters the ledge as a child");
    if (!failures) std::printf("trk_proven ok\n");
    return failures ? 1 : 0;
}
