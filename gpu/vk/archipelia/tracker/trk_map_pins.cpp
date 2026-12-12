// Archipelia: the world map's labels (see trk_map_pins.h). From the owner's own files: PaMapWorld_00 in
// UI/Layout2Archive/Common.Product.100.Nin_Ounce_NVN2.blarc.zs, its panes Pa_<Area>_00 (each a PaMapLocationBtn_00) under
// N_Field_00 and N_Dungeon_00, their translation (a pane record's +0x1c, nx2/prompt_assets.py layout_panes); their parents
// and the map's own pane (P_WorldMap_00, 7680 x 5600) all sit at the origin. Areas the game gives no label (the Temple of
// Time, Ganon's Castle, the Gerudo Training Ground) are shown at the label of the place they are entered from
#include "trk_map_pins.h"

namespace ap::trk {
namespace {
constexpr MapPin kPins[] = {
    // (N_Field_00)
    {"Kokiri Forest", 934, -988, {"Kokiri Forest"}},                   // Pa_KokiriForest_00
    {"Lost Woods", 1548, -774, {"Lost Woods"}},                         // Pa_LostWood_00
    {"Sacred Forest Meadow", 2194, -966, {"Sacred Forest Meadow"}},     // Pa_Meadow_00
    {"Hyrule Field", -752, -520, {"Hyrule Field"}},                     // Pa_Field_00
    {"Lon Lon Ranch", -958, 46, {"Lon Lon Ranch"}},                     // Pa_LonLon_00
    {"Market", -538, 442, {"Market", "Temple of Time"}},                // Pa_Market_00
    {"Hyrule Castle", -706, 1010, {"Hyrule Castle", "Outside Ganon's Castle", "Ganon's Castle"}},   // Pa_Castle_00
    {"Kakariko Village", 928, 278, {"Kakariko Village"}},               // Pa_Village_00
    {"Graveyard", 1906, 654, {"Graveyard"}},                            // Pa_Grave_00
    {"Death Mountain Trail", 482, 934, {"Death Mountain Trail"}},       // Pa_Trail_00
    {"Goron City", 1264, 1140, {"Goron City"}},                         // Pa_GoronCity_00
    {"Death Mountain Crater", 984, 2406, {"Death Mountain Crater"}},    // Pa_Crater_00
    {"Zora's River", 684, -286, {"Zora's River"}},                      // Pa_River_00
    {"Zora's Domain", 1520, -250, {"Zora's Domain"}},                   // Pa_ZoraDomain_00
    {"Zora's Fountain", 2228, -118, {"Zora's Fountain"}},               // Pa_Fountain_00
    {"Lake Hylia", -608, -1768, {"Lake Hylia"}},                        // Pa_Lake_00
    {"Gerudo Valley", -1936, -492, {"Gerudo Valley"}},                  // Pa_Valley_00
    {"Gerudo's Fortress", -2296, 194, {"Gerudo's Fortress", "Gerudo Training Ground"}},   // Pa_Fortress_00
    {"Haunted Wasteland", -2772, 702, {"Haunted Wasteland"}},           // Pa_Desert_00
    {"Desert Colossus", -2518, 1292, {"Desert Colossus"}},              // Pa_Colossus_00
    // (N_Dungeon_00)
    {"Deku Tree", 1474, -1496, {"Deku Tree"}},                          // Pa_DekuTree_00
    {"Dodongo's Cavern", 290, 1686, {"Dodongo's Cavern"}},              // Pa_Dodongo_00
    {"Jabu-Jabu's Belly", 2134, 366, {"Jabu-Jabu's Belly"}},            // Pa_Jabujabu_00
    {"Ice Cavern", 2790, 522, {"Ice Cavern"}},                          // Pa_IceCavern_00
    {"Bottom of the Well", 1360, 832, {"Bottom of the Well"}},          // Pa_Well_00
    {"Forest Temple", 2694, -442, {"Forest Temple"}},                   // Pa_Forest_00
    {"Fire Temple", 1006, 1848, {"Fire Temple"}},                       // Pa_Fire_00
    {"Water Temple", -752, -2288, {"Water Temple"}},                    // Pa_Water_00
    {"Shadow Temple", 2254, 1132, {"Shadow Temple"}},                   // Pa_Shadow_00
    {"Spirit Temple", -2528, 1856, {"Spirit Temple"}},                  // Pa_Spirit_00
};
constexpr int kCount = (int)(sizeof kPins / sizeof *kPins);
}

const MapPin* map_pins(int* n) {
    *n = kCount;
    return kPins;
}

int pin_of(const std::string& area) {
    for (int i = 0; i < kCount; i++)
        for (const char* a : kPins[i].areas)
            if (a && area == a) return i;
    return -1;
}
}
