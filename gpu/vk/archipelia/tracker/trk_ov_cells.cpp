// Archipelia: the on-screen tracker's cells (see trk_ov_cells.h). Pouch names and icon names: gpu/vk/oot_cheat_items.h,
// trk_icon_names.cpp. The menu's own pictures ("menu:") are the songs', the stones' and medallions', the hearts'
#include "trk_ov_cells.h"
#include <algorithm>
#include <cstddef>
#include <cstring>
#include "trk_icon_names.h"
#include "trk_ov_settings.h"
#include "../../vk_menu.h"

namespace ap::trk::ov {
namespace {
constexpr Cell kCellsItems[] = {   // (6 columns: a row each: the pouches, the ranged, the tools, the rest)
    {{{"Item_DekuStick"}}, 1, true}, {{{"Item_DekuNut"}}, 1, true}, {{{"Item_Bomb"}}, 1, true}, {{{"Item_Bombchu"}}, 1, true},
    {{{"Item_MagicBean"}}, 1, true}, {{{"@Bottle"}}, 1, true},
    {{{"Weapon_Range_SlingShot"}}, 1, false, "Item_DekuSeed"}, {{{"Item_Boomerang"}}}, {{{"Weapon_Range_Bow"}}, 1, false, "Item_Arrow_Normal"},
    {{{"Item_Arrow_Fire"}}}, {{{"Item_Arrow_Ice"}}}, {{{"Item_Arrow_Light"}}},
    {{{"Item_Hookshot"}, {"Item_Longshot"}}, 2}, {{{"Item_Hammer"}}}, {{{"Armor_GlassTruth"}}}, {{{"Item_DinFire"}}},
    {{{"Item_FaroreWind"}}}, {{{"Item_NayruLove"}}},
    {{{"Item_Ocarina_Fairy"}, {"Item_Ocarina_Time"}}, 2}, {{{"Item_ZeldaLetter"}}}, {{{"Item_AgonyStone"}}}, {{{"Item_Token_Gerudo"}}},
};
constexpr Cell kCellsEquipment[] = {   // (6 columns: the swords and the shields, the tunics and the boots)
    {{{"Weapon_Sword_Kokiri"}}}, {{{"Weapon_Sword_Master"}}}, {{{"Weapon_Sword_Giant"}, {"Weapon_Sword_Biggoron"}}, 2},
    {{{"Weapon_Shield_Deku"}}}, {{{"Weapon_Shield_Hylian"}}}, {{{"Weapon_Shield_Mirror"}}},
    {{{"$always", "Armor_Adult_Normal"}}}, {{{"Armor_Adult_Goron"}}}, {{{"Armor_Adult_Zora"}}},
    {{{"Armor_Adult_HeavyBoot"}}}, {{{"Armor_Adult_HoverBoot"}}},
};
constexpr Cell kCellsUpgrades[] = {   // (8 columns, one line)
    {{{"Armor_Child_Gauntlet_Goron"}, {"Armor_Adult_Gauntlet_Silver"}, {"Armor_Adult_Gauntlet_Gold"}}, 3},
    {{{"Item_Scale_Silver"}, {"Item_Scale_Gold"}}, 2},
    {{{"Item_Wallet_Medium"}, {"Item_Wallet_Large"}}, 2},
    {{{"Item_BombBag_Small"}, {"Item_BombBag_Medium"}, {"Item_BombBag_Large"}}, 3},
    {{{"Item_Quiver_Small"}, {"Item_Quiver_Medium"}, {"Item_Quiver_Large"}}, 3},
    {{{"Item_BulletBag_Small"}, {"Item_BulletBag_Medium"}, {"Item_BulletBag_Large"}}, 3},
    {{{"Item_StickBag_Small"}, {"Item_StickBag_Medium"}, {"Item_StickBag_Large"}}, 3},
    {{{"Item_NutBag_Small"}, {"Item_NutBag_Medium"}, {"Item_NutBag_Large"}}, 3},
};
// (the songs' colours: the game's songbook, lifted about 12% toward their brighter tone so they read on the game's picture)
constexpr unsigned kSongWhite = 0xEFE8CF, kMinuet = 0x69AD56, kBolero = 0xCA5149, kSerenade = 0x5574D1, kRequiem = 0xC87D3D,
                   kNocturne = 0x885ADF, kPrelude = 0xCDC159;
constexpr Cell kCellsSongs[] = {
    {{{"Item_Melody_ZeldaLullaby", "menu:OcarinaMelodyIcon_00"}}, 1, false, nullptr, kSongWhite},
    {{{"Item_Melody_EponaSong", "menu:OcarinaMelodyIcon_01"}}, 1, false, nullptr, kSongWhite},
    {{{"Item_Melody_SariaSong", "menu:OcarinaMelodyIcon_02"}}, 1, false, nullptr, kSongWhite},
    {{{"Item_Melody_SunSong", "menu:OcarinaMelodyIcon_03"}}, 1, false, nullptr, kSongWhite},
    {{{"Item_Melody_TimeSong", "menu:OcarinaMelodyIcon_04"}}, 1, false, nullptr, kSongWhite},
    {{{"Item_Melody_StormSong", "menu:OcarinaMelodyIcon_05"}}, 1, false, nullptr, kSongWhite},
    {{{"Item_Melody_ForestMinuet", "menu:OcarinaMelodyIcon_07"}}, 1, false, nullptr, kMinuet},
    {{{"Item_Melody_FireBolero", "menu:OcarinaMelodyIcon_08"}}, 1, false, nullptr, kBolero},
    {{{"Item_Melody_WaterSerenade", "menu:OcarinaMelodyIcon_09"}}, 1, false, nullptr, kSerenade},
    {{{"Item_Melody_SpiritRequiem", "menu:OcarinaMelodyIcon_10"}}, 1, false, nullptr, kRequiem},
    {{{"Item_Melody_ShadowNocturne", "menu:OcarinaMelodyIcon_11"}}, 1, false, nullptr, kNocturne},
    {{{"Item_Melody_LightPrelude", "menu:OcarinaMelodyIcon_12"}}, 1, false, nullptr, kPrelude},
};
constexpr Cell kCellsQuest[] = {
    {{{"Item_Stone_Forest", "menu:DataFileImportantIcon_00"}}}, {{{"Item_Stone_Fire", "menu:DataFileImportantIcon_01"}}},
    {{{"Item_Stone_Water", "menu:DataFileImportantIcon_02"}}}, {{{"Item_Medal_Forest", "menu:DataFileImportantIcon_04"}}},
    {{{"Item_Medal_Fire", "menu:DataFileImportantIcon_05"}}}, {{{"Item_Medal_Water", "menu:DataFileImportantIcon_06"}}},
    {{{"Item_Medal_Spirit", "menu:DataFileImportantIcon_07"}}}, {{{"Item_Medal_Shadow", "menu:DataFileImportantIcon_08"}}},
    {{{"Item_Medal_Light", "menu:DataFileImportantIcon_03"}}},
};
constexpr Cell kCellsMasks[] = {
    {{{"Armor_Child_Mask_Keaton"}}}, {{{"Armor_Child_Mask_Skull"}}}, {{{"Armor_Child_Mask_Spooky"}}}, {{{"Armor_Child_Mask_Bunny"}}},
    {{{"Armor_Child_Mask_Goron"}}}, {{{"Armor_Child_Mask_Zora"}}}, {{{"Armor_Child_Mask_Gerudo"}}}, {{{"Armor_Child_Mask_Truth"}}},
    {{{"@Weird Egg"}}}, {{{"@Chicken"}}}, {{{"@Pocket Egg"}}}, {{{"@Cojiro"}}}, {{{"@Odd Mushroom"}}}, {{{"@Odd Potion"}}},
    {{{"@Poachers Saw"}}}, {{{"@Broken Sword"}}}, {{{"@Prescription"}}}, {{{"@Eyeball Frog"}}}, {{{"@Eyedrops"}}}, {{{"@Claim Check"}}},
};
constexpr Cell kCellsHearts[] = {
    {{{"$pieces", "menu:CollectHeartPiece_03"}}, 1, true},   // (the clear glass heart: look_of picks the one of the pieces held)
    {{{"Item_FairyBless_MP"}, {"Item_FairyBless_MPDouble"}}, 2}, {{{"Item_FairyBless_DefenseDouble"}}},
    {{{"Item_Token_Gold"}}, 1, true},
};
template <std::size_t N> constexpr Group make(const Cell (&cells)[N], int cols) { return Group{cells, (int)N, cols}; }
}

Group group_of(int cat) {
    switch (cat) {
    case kItems: return make(kCellsItems, 6);
    case kEquipment: return make(kCellsEquipment, 6);
    case kUpgrades: return make(kCellsUpgrades, 8);
    case kSongs: return make(kCellsSongs, 6);
    case kQuest: return make(kCellsQuest, 9);
    case kMasks: return make(kCellsMasks, 7);
    case kHearts: return make(kCellsHearts, 4);
    default: return Group{nullptr, 0, 1};
    }
}

int count_of(const Step& step, const Held& held) {
    const std::string name = step.pouch;
    if (name == "$pieces") {   // (found in all; with no seed listed nothing names them)
        int n = held.seed ? 0 : -1;
        for (const auto& [item, have] : held.store)
            if (item.rfind("Piece of Heart", 0) == 0) n += have;   // (the treasure chest game's has a name of its own)
        return n;
    }
    if (name == "$always") return 1;
    if (name[0] == '@') {
        const std::string logic = name.substr(1);
        if (logic == "Bottle") {   // (every bottle: the empty one, the filled ones and Ruto's Letter)
            int n = 0;
            for (const auto& [item, have] : held.store)
                if (item == "Bottle" || item == "Rutos Letter" || item.rfind("Bottle with ", 0) == 0) n += have;
            return n;
        }
        const auto it = held.store.find(logic);
        return it == held.store.end() ? 0 : it->second;
    }
    return std::max(0, ::mkwvk::menu_item_held(step.pouch));
}

Look look_of(const Cell& cell, const Held& held) {
    const auto icon_of = [](const Step& s) -> std::string {
        if (s.icon) return s.icon;
        if (s.pouch[0] == '@') {
            const char* own = item_icon(s.pouch + 1);
            return own ? own : "";
        }
        return s.pouch;
    };
    if (!std::strcmp(cell.steps[0].pouch, "$pieces")) {   // (the picture: the ones toward the next heart, clear glass at none; the number: all found)
        const int n = std::min(3, held.feed.pieces);
        return Look{n > 0 ? "menu:CollectHeartPiece_0" + std::to_string(n - 1) : icon_of(cell.steps[0]), true, count_of(cell.steps[0], held)};
    }
    for (int i = cell.n - 1; i >= 0; i--) {
        const int count = count_of(cell.steps[i], held);
        if (count <= 0) continue;
        const int amount = cell.of ? count_of(Step{cell.of}, held) : cell.amount ? count : -1;
        return Look{icon_of(cell.steps[i]), true, amount, cell.n > 1 ? i + 1 : -1, cell.tint};
    }
    return Look{icon_of(cell.steps[0]), false};
}
}
