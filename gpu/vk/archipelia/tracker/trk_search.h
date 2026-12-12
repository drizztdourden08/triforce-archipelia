// Archipelia: the reach search over an OOTRR world (port of archipelago/ootrr/logic.py Search and explore; MIT, OOTRR).
// Regions are reached per age (0 adult, 1 child) from the root; an exit or a location opens when its rule holds with the
// items counted; a location reached gives its event, or the item placed there
#pragma once
#include <map>
#include <vector>
#include "trk_rule.h"
#include "trk_world.h"

namespace ap::trk {
class Search : public TodAsk {
public:
    explicit Search(const World& w);
    void add(int item, int k = 1);
    void settle(const std::map<int, int>& place);   // location to item: what reaching a location gives
    bool won() const;
    bool loc_access(int loc);                       // the location's region reached and its rule holding, at either age
    bool visited(int loc) const { return visited_[loc]; }
    bool reached(int age, int region) const { return reached_[age][region]; }
    bool loc_rule_holds(int loc, int age) { return test(w_.loc_rule[loc], age, w_.loc_region[loc]); }   // wherever its region is
    void enter(int age, int region);                // a region reached whatever the exits' rules say, after settle()
    bool reach_tod(int region, int age, int flag) override;
    const std::vector<int>& counts() const { return cnt_; }

private:
    void push(int a, int s, bool op);
    bool wanted(int l) const;
    void reach(int a, int r);
    bool test(const nlohmann::json& rule, int a, int region);
    void step(int a, int s);
    bool requeue_tod();
    bool expand_tod(int goal, int a, int flag);

    const World& w_;
    std::vector<int> cnt_;
    std::vector<bool> visited_;
    std::vector<bool> reached_[2], open_[2], queued_[2];
    std::vector<int> tods_[2], queue_[2];
    bool dirty_ = false;
    const std::map<int, int>* place_ = nullptr;
};

/// A search from the world's start items plus `extra` (item, count), settled with `place`
Search explore(const World& w, const std::map<int, int>& place, const std::vector<std::pair<int, int>>& extra = {});
}
