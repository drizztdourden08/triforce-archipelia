// Archipelia: the game's icons for items and location kinds (see trk_icon_names.h)
#include "trk_icon_names.h"
#include <cstdlib>
#include <unordered_map>

namespace ap::trk {
namespace {
const std::unordered_map<std::string, const char*>& exact() {
    static const std::unordered_map<std::string, const char*> m = {
        {"Boomerang", "Item_Boomerang"}, {"Lens of Truth", "Armor_GlassTruth"}, {"Megaton Hammer", "Item_Hammer"},
        {"Progressive Hookshot", "Item_Hookshot"}, {"Progressive Strength Upgrade", "Armor_Child_Gauntlet_Goron"},
        {"Bomb Bag", "Item_BombBag_Small"}, {"Bow", "Weapon_Range_Bow"}, {"Slingshot", "Weapon_Range_SlingShot"},
        {"Progressive Wallet", "Item_Wallet_Medium"}, {"Progressive Scale", "Item_Scale_Silver"},
        {"Deku Nut Capacity", "Item_NutBag_Medium"}, {"Deku Stick Capacity", "Item_StickBag_Medium"},
        {"Magic Meter", "Item_FairyBless_MP"}, {"Double Defense", "Item_FairyBless_DefenseDouble"},
        {"Ocarina", "Item_Ocarina_Fairy"}, {"Fire Arrows", "Item_Arrow_Fire"}, {"Ice Arrows", "Item_Arrow_Ice"},
        {"Light Arrows", "Item_Arrow_Light"}, {"Dins Fire", "Item_DinFire"}, {"Farores Wind", "Item_FaroreWind"},
        {"Nayrus Love", "Item_NayruLove"}, {"Kokiri Sword", "Weapon_Sword_Kokiri"}, {"Giants Knife", "Weapon_Sword_Giant"},
        {"Biggoron Sword", "Weapon_Sword_Biggoron"}, {"Deku Shield", "Weapon_Shield_Deku"},
        {"Hylian Shield", "Weapon_Shield_Hylian"}, {"Mirror Shield", "Weapon_Shield_Mirror"},
        {"Goron Tunic", "Armor_Adult_Goron"}, {"Zora Tunic", "Armor_Adult_Zora"}, {"Iron Boots", "Armor_Adult_HeavyBoot"},
        {"Hover Boots", "Armor_Adult_HoverBoot"}, {"Stone of Agony", "Item_AgonyStone"},
        {"Gerudo Membership Card", "Item_Token_Gerudo"}, {"Gold Skulltula Token", "Item_Token_Gold"},
        {"Magic Bean", "Item_MagicBean"}, {"Magic Bean Pack", "Item_MagicBean"}, {"Bottle", "Item_Bottle"},
        {"Rutos Letter", "Item_Bottle_Letter"}, {"Milk", "Item_Bottle_Milk"}, {"Bottle with Milk", "Item_Bottle_Milk"},
        {"Blue Potion", "Item_Bottle_BluePotion"}, {"Bottle with Red Potion", "Item_Bottle_RedPotion"},
        {"Bottle with Green Potion", "Item_Bottle_GreenPotion"}, {"Bottle with Blue Potion", "Item_Bottle_BluePotion"},
        {"Bottle with Fairy", "Item_Bottle_Fairy"}, {"Bottle with Fish", "Item_Bottle_Fish"},
        {"Bottle with Blue Fire", "Item_Bottle_BlueFire"}, {"Bottle with Bugs", "Item_Bottle_Bug"},
        {"Bottle with Big Poe", "Item_Bottle_BigPoe"}, {"Bottle with Poe", "Item_Bottle_Poe"},
        {"Zeldas Letter", "Item_ZeldaLetter"}, {"Weird Egg", "Item_WeirdEgg"}, {"Chicken", "Item_AlarmCucco"},
        {"Pocket Egg", "Item_PocketEgg"}, {"Pocket Cucco", "Item_PocketCucco"}, {"Cojiro", "Item_CojiroCucco"},
        {"Odd Mushroom", "Item_OddMushroom"}, {"Odd Potion", "Item_OddPowder"}, {"Poachers Saw", "Item_PoacherSaw"},
        {"Broken Sword", "Item_BrokenSword"}, {"Prescription", "Item_Prescription"}, {"Eyeball Frog", "Item_EyeballFrog"},
        {"Eyedrops", "Item_EyeDrop"}, {"Claim Check", "Item_ClaimCheck"}, {"Keaton Mask", "Armor_Child_Mask_Keaton"},
        {"Skull Mask", "Armor_Child_Mask_Skull"}, {"Spooky Mask", "Armor_Child_Mask_Spooky"},
        {"Bunny Hood", "Armor_Child_Mask_Bunny"}, {"Goron Mask", "Armor_Child_Mask_Goron"},
        {"Zora Mask", "Armor_Child_Mask_Zora"}, {"Gerudo Mask", "Armor_Child_Mask_Gerudo"},
        {"Mask of Truth", "Armor_Child_Mask_Truth"}, {"Business Scrub Seed", "Item_ScrubBusinessSeed"},
        {"Bombchus", "Item_Bombchu"}, {"Bomb (1)", "Item_Bomb"},
        {"Red Potion", "Item_Bottle_RedPotion"}, {"Green Potion", "Item_Bottle_GreenPotion"},   // (a shop's, "Buy " cut off)
        {"Fish", "Item_Bottle_Fish"}, {"Blue Fire", "Item_Bottle_BlueFire"}, {"Bottle Bug", "Item_Bottle_Bug"},
        {"Poe", "Item_Bottle_Poe"}, {"Fairy's Spirit", "Item_Bottle_Fairy"},
        // (names the folder has pictures for: the Master Sword, the Longshot, the Ocarina of Time, the two gauntlets)
        {"Master Sword", "Weapon_Sword_Master"}, {"Longshot", "Item_Longshot"}, {"Ocarina of Time", "Item_Ocarina_Time"},
        {"Silver Gauntlets", "Armor_Adult_Gauntlet_Silver"}, {"Golden Gauntlets", "Armor_Adult_Gauntlet_Gold"},
        {"Progressive Magic Meter", "Item_FairyBless_MP"},
        // (the menu archive's own: the rewards as the Load list shows them, the songs' symbols, the hearts)
        {"Kokiri Emerald", "menu:DataFileImportantIcon_00"}, {"Goron Ruby", "menu:DataFileImportantIcon_01"},
        {"Zora Sapphire", "menu:DataFileImportantIcon_02"}, {"Light Medallion", "menu:DataFileImportantIcon_03"},
        {"Forest Medallion", "menu:DataFileImportantIcon_04"}, {"Fire Medallion", "menu:DataFileImportantIcon_05"},
        {"Water Medallion", "menu:DataFileImportantIcon_06"}, {"Spirit Medallion", "menu:DataFileImportantIcon_07"},
        {"Shadow Medallion", "menu:DataFileImportantIcon_08"}, {"Zeldas Lullaby", "menu:OcarinaMelodyIcon_00"},
        {"Eponas Song", "menu:OcarinaMelodyIcon_01"}, {"Sarias Song", "menu:OcarinaMelodyIcon_02"},
        {"Suns Song", "menu:OcarinaMelodyIcon_03"}, {"Song of Time", "menu:OcarinaMelodyIcon_04"},
        {"Song of Storms", "menu:OcarinaMelodyIcon_05"}, {"Scarecrow Song", "menu:OcarinaMelodyIcon_06"},
        {"Minuet of Forest", "menu:OcarinaMelodyIcon_07"}, {"Bolero of Fire", "menu:OcarinaMelodyIcon_08"},
        {"Serenade of Water", "menu:OcarinaMelodyIcon_09"}, {"Requiem of Spirit", "menu:OcarinaMelodyIcon_10"},
        {"Nocturne of Shadow", "menu:OcarinaMelodyIcon_11"}, {"Prelude of Light", "menu:OcarinaMelodyIcon_12"},
        {"Heart Container", "menu:CollectHeartBase_00"}, {"Recovery Heart", "menu:HeartW_00_ASTC4x4"}, {"Heart", "menu:HeartW_00_ASTC4x4"},
    };
    return m;
}

/// the families counted in brackets: "Bombs (10)", "Deku Nuts (5)", "Rupees (Treasure Chest Game) (20)"
const char* family(const std::string& base) {
    static const std::unordered_map<std::string, const char*> m = {
        {"Bombs", "Item_Bomb"}, {"Bombchus", "Item_Bombchu"}, {"Bombchu", "Item_Bombchu"}, {"Deku Nuts", "Item_DekuNut"},
        {"Deku Nut", "Item_DekuNut"}, {"Deku Stick", "Item_DekuStick"}, {"Deku Sticks", "Item_DekuStick"},
        {"Deku Seeds", "Item_DekuSeed"}, {"Arrows", "Item_Arrow_Normal"}, {"Boss Key", "Item_Dungeon_BossKey"},
        {"Compass", "Item_Dungeon_Compass"}, {"Map", "Item_Dungeon_Map"}, {"Small Key", "Item_Dungeon_SmallKey"},
        {"Small Key Ring", "Item_Dungeon_SmallKey"}, {"Piece of Heart", "menu:MapIconCollectHeartPiece_00"},
    };
    const auto it = m.find(base);
    return it == m.end() ? nullptr : it->second;
}

const char* rupee(const std::string& item) {   // (the count is the last bracket)
    const size_t open = item.rfind('(');
    if (open == std::string::npos) return nullptr;
    const int n = std::atoi(item.c_str() + open + 1);
    return n == 1 ? "Obj_Rupee_Green" : n == 5 ? "Obj_Rupee_Blue" : n == 20 ? "Obj_Rupee_Red" : n == 50 ? "Obj_Rupee_Purple"
         : n == 200 ? "Obj_Rupee_Gold" : nullptr;
}
}

const char* item_icon(const std::string& item) {
    std::string name = item;
    if (name.rfind("Buy ", 0) == 0) {   // (a shop's: the thing sold, without its price)
        name.erase(0, 4);
        if (const size_t f = name.find(" for "); f != std::string::npos) name.erase(f);
    }
    if (const auto it = exact().find(name); it != exact().end()) return it->second;
    if (name.rfind("Rupee", 0) == 0) return rupee(name);
    const size_t open = name.find(" (");
    return family(name.substr(0, open));   // (npos: the whole name)
}

const char* location_icon(const std::string& location) {
    if (location.find(" GS ") != std::string::npos) return "Item_Token_Gold";
    if (location.find("Deku Scrub") != std::string::npos) return "Item_ScrubBusinessSeed";
    return nullptr;
}
}
