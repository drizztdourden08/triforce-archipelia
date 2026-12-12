// Archipelia: the Tracker's live store (docs/archipelia/tracker.md). The service thread writes (a slot connected, items
// received, locations checked, access recomputed); the menu thread reads snapshot() each frame it draws the page. One mutex.
#pragma once
#include <cstdint>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <vector>
#include "trk_types.h"

namespace ap::trk {
class Store {
public:
    void begin(Source source, std::vector<Loc> locs);            // a new seed: its locations (checked and access cleared)
    void end();                                                  // the session ended: nothing listed
    void set_checked_ids(const std::set<int64_t>& ids);         // Archipelago: the server's whole checked set
    void add_checked_ids(const std::vector<int64_t>& ids);      // Archipelago: newly checked
    /// local: the whole checked set, by location name (the save in play: trk_watch.h); dropped when `gen` is not the seed's
    void set_checked_names(uint64_t gen, const std::set<std::string>& names);
    void set_held(const std::map<std::string, int>& held);       // the items held now, by the logic's item name
    /// by index, as Work::locs; dropped when `gen` is not the seed's any more (begin or end came meanwhile)
    void set_access(uint64_t gen, const std::vector<Access>& access, const std::vector<int>& spheres);
    void set_status(const std::string& status);
    /// drops the rows not named (a local seed's spoiler lists fixed locations too; the world says which are shuffled)
    void keep_only(uint64_t gen, const std::set<std::string>& names);
    std::map<std::string, int> held() const;                    // a copy of the items held now (the on-screen tracker reads it)
    uint64_t gen() const;
    uint64_t version() const;                                    // the snapshot's version, without the copy
    Source source() const;

    Snapshot snapshot() const;                                   // a copy
    bool dirty() const;                                          // held items or checks changed since take_work()
    struct Work { uint64_t gen; Source source; std::vector<Loc> locs; std::map<std::string, int> held; };
    Work take_work();                                            // what a recompute needs; clears dirty

private:
    void touched_locked();
    mutable std::mutex mu_;
    Snapshot s_;
    std::map<std::string, int> held_;
    bool dirty_ = false;
    uint64_t gen_ = 0;   // the seed's generation: one more at each begin and end
};

Store& store();   // the one store of the process
}
