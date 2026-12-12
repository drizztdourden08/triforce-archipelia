// Archipelia: a location's hint area from its name (see trk_area.h). OOTR names every location after its area: an
// abbreviation (KF, LW, ...) or the area's full name (dungeons, Graveyard); songs and bosses name a person or a boss
#include "trk_area.h"
#include <cstring>

namespace ap::trk {
namespace {
struct Prefix { const char* prefix; const char* area; };
// (the longest first where one prefix starts another: "Ganons Castle" before "Ganons")
constexpr Prefix kPrefixes[] = {
    {"KF ", "Kokiri Forest"}, {"LW ", "Lost Woods"}, {"SFM ", "Sacred Forest Meadow"}, {"HF ", "Hyrule Field"},
    {"LLR ", "Lon Lon Ranch"}, {"Market ", "Market"}, {"MK ", "Market"}, {"ToT ", "Temple of Time"},
    {"HC ", "Hyrule Castle"}, {"OGC ", "Outside Ganon's Castle"}, {"Kak ", "Kakariko Village"},
    {"Graveyard ", "Graveyard"}, {"DMT ", "Death Mountain Trail"}, {"GC ", "Goron City"},
    {"DMC ", "Death Mountain Crater"}, {"ZR ", "Zora's River"}, {"ZD ", "Zora's Domain"}, {"ZF ", "Zora's Fountain"},
    {"LH ", "Lake Hylia"}, {"GV ", "Gerudo Valley"}, {"GF ", "Gerudo's Fortress"}, {"Wasteland ", "Haunted Wasteland"},
    {"Colossus ", "Desert Colossus"}, {"Deku Tree ", "Deku Tree"}, {"Dodongos Cavern ", "Dodongo's Cavern"},
    {"Jabu Jabus Belly ", "Jabu-Jabu's Belly"}, {"Bottom of the Well ", "Bottom of the Well"},
    {"Forest Temple ", "Forest Temple"}, {"Fire Temple ", "Fire Temple"}, {"Water Temple ", "Water Temple"},
    {"Shadow Temple ", "Shadow Temple"}, {"Spirit Temple ", "Spirit Temple"}, {"Ice Cavern ", "Ice Cavern"},
    {"Gerudo Training Ground ", "Gerudo Training Ground"}, {"Ganons Castle ", "Ganon's Castle"},
    {"Ganons Tower ", "Ganon's Castle"},
};
// (the songs and gifts named after who gives them: where they are given)
constexpr Prefix kWhole[] = {
    {"Song from Impa", "Hyrule Castle"}, {"Song from Malon", "Lon Lon Ranch"}, {"Song from Saria", "Sacred Forest Meadow"},
    {"Song from Royal Familys Tomb", "Graveyard"}, {"Song from Ocarina of Time", "Hyrule Field"},
    {"Song from Windmill", "Kakariko Village"}, {"Sheik in Forest", "Sacred Forest Meadow"}, {"Sheik in Crater", "Death Mountain Crater"},
    {"Sheik in Ice Cavern", "Ice Cavern"}, {"Sheik at Colossus", "Desert Colossus"}, {"Sheik in Kakariko", "Kakariko Village"},
    {"Sheik at Temple", "Temple of Time"}, {"Links Pocket", "Link's Pocket"}, {"Ganon", "Ganon's Castle"},
};
}

std::string area_of(const std::string& name) {
    for (const Prefix& p : kWhole)
        if (name == p.prefix) return p.area;
    for (const Prefix& p : kPrefixes)
        if (name.compare(0, std::strlen(p.prefix), p.prefix) == 0) return p.area;
    return "Other";
}
}
