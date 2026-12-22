// Archipelia: supplementary detect table (see ap_detect_extra.h). Flag names are all in the game's GameDataList flag list.
// Sources: the owner's save study (OOTRR tool notes, two real saves) and the neighbouring flag names of the list.
#include "ap_detect_extra.h"

#include <map>

namespace ap {
namespace {
struct Extra { const char* location; const char* flag; bool also = false; };   // also: OR-ed into the world's own entry

const Extra kExtra[] = {
    // set in a real save where the scrub was done (high); the sold flag, written after the sale
    {"DMC Deku Scrub", "DeathMountain_Enemy_Scrub_Business_HeartPiece_01"},
    // the OOTRR tool grades it likely; no save had it set (low): written by the Gerudo Fortress cow's milk event
    {"GF Cow", "HavePlayedEvent.GiveMilk_GerudoFortress"},
    // the frog choir's per-song flags, named by song in the list (medium-low: no save had one set, the pattern is exact)
    {"ZR Frogs Zeldas Lullaby", "MiniGame_FrogTenors_ZeldaLullaby"},
    {"ZR Frogs Eponas Song", "MiniGame_FrogTenors_EponaSong"},
    {"ZR Frogs Sarias Song", "MiniGame_FrogTenors_SariaSong"},
    {"ZR Frogs Suns Song", "MiniGame_FrogTenors_SunSong"},
    {"ZR Frogs Song of Time", "MiniGame_FrogTenors_TimeSong"},
    {"ZR Frogs in the Rain", "MiniGame_FrogTenors_StormSong"},
    // set by the first win of the insect-repellent game, documented by the OOTRR tool (medium)
    {"ZR Frogs Bug Game", "MiniGame_FrogTenors_InsectRepellent"},
    // I-103: OOTRR's per-cow flows (Animal_Cow_<name>.bfevfl, PushToBottleMilk) set the cow's HavePlayedEvent.Dm_StaffCredit
    // marker and give the item before the bottle query, but OOTRR.Check.<id> only on the milk-into-bottle branch, so a
    // player with no empty bottle gets the item and the world's flag never comes (high: read from the mod's flows)
    {"HF Cow Grotto Cow", "HavePlayedEvent.Dm_StaffCredit_0024", true},
    {"LLR Stables Left Cow", "HavePlayedEvent.Dm_StaffCredit_0025", true},
    {"LLR Stables Right Cow", "HavePlayedEvent.Dm_StaffCredit_0026", true},
    {"DMT Cow Grotto Cow", "HavePlayedEvent.Dm_StaffCredit_0029", true},
    {"Kak Impas House Cow", "HavePlayedEvent.Dm_StaffCredit_0030", true},
    // Left out: the cows of the shared Animal_Cow flow (KF Links House, GV, GF); its markers 0023, 0027, 0028 are not tied
    // to one cow by name. Left out: the six Ice Trap chests (Spirit Temple First Mirror Left, GTG Heavy Block Fourth, Ganons Castle Water
    // Trial Left, Light Trial Second Left / First Right / Third Right). Their IsTreasureBoxOpen.<hash> flags are not in
    // the list and the 30 unused ones belong to other chests, and no opened chest sets its object key in the saves.
};
}  // namespace

std::string extra_mark_flag(const std::vector<std::string>& flags) {
    for (const Extra& e : kExtra) {
        const std::string name = e.location;
        if (name.find("Cow") == std::string::npos && name.find("Scrub") == std::string::npos) continue;
        for (const std::string& f : flags)
            if (f == e.flag) return f;
    }
    return {};
}

int add_extra_detect(SlotData& sd, const std::set<int64_t>& room_ids, const std::function<std::string(int64_t)>& location_name) {
    std::set<std::string> taken;
    std::map<int64_t, size_t> at;
    for (size_t i = 0; i < sd.detect.size(); i++) {
        at[sd.detect[i].id] = i;
        taken.insert(sd.detect[i].flags.begin(), sd.detect[i].flags.end());
    }
    int added = 0;
    for (int64_t id : room_ids) {
        const auto own = at.find(id);
        const std::string name = location_name(id);
        for (const Extra& e : kExtra) {
            if (name != e.location || taken.count(e.flag)) continue;
            if (own != at.end() && !e.also) continue;
            if (own != at.end()) {
                sd.detect[own->second].flags.push_back(e.flag);
            } else {
                Detect d;
                d.id = id;
                d.flags.push_back(e.flag);
                at[id] = sd.detect.size();
                sd.detect.push_back(std::move(d));
            }
            taken.insert(e.flag);
            added++;
            break;
        }
    }
    return added;
}
}  // namespace ap
