// Archipelia: supplementary detect table (see ap_detect_extra.h). Flag names are all in the game's GameDataList flag list.
// Sources: the owner's save study (OOTRR tool notes, two real saves) and the neighbouring flag names of the list.
#include "ap_detect_extra.h"

namespace ap {
namespace {
struct Extra { const char* location; const char* flag; };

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
    // Left out: the six Ice Trap chests (Spirit Temple First Mirror Left, GTG Heavy Block Fourth, Ganons Castle Water
    // Trial Left, Light Trial Second Left / First Right / Third Right). Their IsTreasureBoxOpen.<hash> flags are not in
    // the list and the 30 unused ones belong to other chests, and no opened chest sets its object key in the saves.
};
}  // namespace

int add_extra_detect(SlotData& sd, const std::set<int64_t>& room_ids, const std::function<std::string(int64_t)>& location_name) {
    std::set<std::string> taken;
    std::set<int64_t> has;
    for (const Detect& d : sd.detect) {
        has.insert(d.id);
        taken.insert(d.flags.begin(), d.flags.end());
    }
    int added = 0;
    for (int64_t id : room_ids) {
        if (has.count(id)) continue;
        const std::string name = location_name(id);
        for (const Extra& e : kExtra) {
            if (name != e.location || taken.count(e.flag)) continue;
            Detect d;
            d.id = id;
            d.flags.push_back(e.flag);
            sd.detect.push_back(std::move(d));
            taken.insert(e.flag);
            added++;
            break;
        }
    }
    return added;
}
}  // namespace ap
