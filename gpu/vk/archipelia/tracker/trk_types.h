// Archipelia: the Tracker tab's data (docs/archipelia/tracker.md): a location, its state, and what the page lists
#pragma once
#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

namespace ap::trk {
/// the steady clock in milliseconds: Snapshot::updated_ms and the live line's "updated Ns ago"
inline int64_t now_ms() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

enum class Access { Unknown, Locked, Available, Checked };
enum class Filter { Available, Locked, Checked, All };
enum class Group { Region, Sphere };
enum class Source { None, Archipelago, Local };

constexpr int kNoSphere = -1;   // a location the sweep from our own items never reaches (it needs another world's item)

struct Loc {
    std::string name, area;     // the logic's location name; its hint area (trk_area.h)
    int64_t ap_id = 0;          // the Archipelago location id (0 in a local seed)
    std::string item, player;   // what is there and for whom; item empty: not known ("-")
    bool own = true;            // the item is ours (player is our slot)
    bool our_game = true;       // its player is on our game, so the item is one of the game's and has its icon
    bool progression = false;
    int sphere = kNoSphere;
    bool checked = false;
    bool hinted = false;        // a hint names this check (bought or given): its item shows for good (trk_hinted.h)
    Access access = Access::Unknown;
};

struct Counts { int available = 0, locked = 0, checked = 0, total = 0; };

struct Snapshot {
    Source source = Source::None;
    std::vector<Loc> locs;
    Counts counts;
    uint64_t version = 0;       // grows with every change: the page redraws on a new one
    int64_t updated_ms = 0;     // steady clock, ms: the last change
    std::string status;         // why access is unknown, when it is (no OOTRR, the export failed); empty when fine
};

/// One group of rows: its title, its checked count of its total, the rows (indexes into Snapshot::locs)
struct Section {
    std::string title;
    int checked = 0, total = 0;
    std::vector<int> rows;
};

Counts count(const std::vector<Loc>& locs);
const char* filter_name(Filter f);
const char* group_name(Group g);
}
