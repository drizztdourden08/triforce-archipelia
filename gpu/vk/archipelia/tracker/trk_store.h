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
/// The items held, by the logic's name: the items of our own checked locations and, in a room, the ones received. The room
/// sends only the other worlds' items and its start_inventory (ap_client.h kItemsHandling), never our own finds, so none is twice
std::map<std::string, int> held_all(Source source, const std::map<std::string, int>& received, const std::vector<Loc>& locs);

class Store {
public:
    /// a new seed: its locations (checked and access cleared). carry: the seed listed before is the same one (a room joined
    /// after the list was made without it): the access, the spheres and the held items stay until the recompute, so the page
    /// never shows an empty or unknown list in between
    void begin(Source source, std::vector<Loc> locs, bool carry = false);
    /// a line that stands over the status until begin or end (why the list is what this PC knows); empty clears it
    void set_standing(const std::string& text);
    void end();                                                  // the session ended: nothing listed
    /// Archipelago: the checks of our world a hint names (location ids); they stay marked until the next seed begins
    void set_hinted(const std::set<int64_t>& ids);
    void set_checked_ids(const std::set<int64_t>& ids);         // Archipelago: the server's whole checked set
    void add_checked_ids(const std::vector<int64_t>& ids);      // Archipelago: newly checked
    /// local: the whole checked set, by location name (the save in play: trk_watch.h); dropped when `gen` is not the seed's
    void set_checked_names(uint64_t gen, const std::set<std::string>& names);
    void set_held(const std::map<std::string, int>& held);       // the items received, by the logic's item name
    /// by index, as Work::locs; dropped when `gen` is not the seed's any more (begin or end came meanwhile)
    void set_access(uint64_t gen, const std::vector<Access>& access, const std::vector<int>& spheres);
    void set_status(const std::string& status);
    /// drops the rows not named (a local seed's spoiler lists fixed locations too; the world says which are shuffled)
    void keep_only(uint64_t gen, const std::set<std::string>& names);
    std::map<std::string, int> held() const;                    // held_all of now (the on-screen tracker reads it)
    uint64_t gen() const;
    Counts counts() const;                                      // the check counts, without the copy of the list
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
    std::string standing_;
    std::set<int64_t> hinted_;
    std::map<std::string, int> held_;
    bool dirty_ = false;
    uint64_t gen_ = 0;   // the seed's generation: one more at each begin and end
};

Store& store();   // the one store of the process
}
