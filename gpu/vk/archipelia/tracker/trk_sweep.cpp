// Archipelia: the Tracker's access and spheres (see trk_sweep.h; logic.py Bundle.sweep, and the playthrough's spheres)
#include "trk_sweep.h"
#include "trk_proven.h"
#include "trk_search.h"

namespace ap::trk {
namespace {
std::vector<std::pair<int, int>> extra_of(const World& w, const std::map<std::string, int>& held) {
    std::vector<std::pair<int, int>> out;
    for (const auto& [name, k] : held) {
        const auto it = w.item_ix.find(name);
        if (k > 0 && it != w.item_ix.end()) out.emplace_back(it->second, k);
    }
    return out;
}

/// location index in the world for each row (-1: the world has no such location)
std::vector<int> world_index(const World& w, const std::vector<Loc>& locs) {
    std::vector<int> out(locs.size(), -1);
    for (size_t i = 0; i < locs.size(); i++) {
        const auto it = w.loc_ix.find(locs[i].name);
        if (it != w.loc_ix.end()) out[i] = it->second;
    }
    return out;
}

void spheres_of(const Bundle& b, const Store::Work& work, const std::vector<int>& ix, std::vector<int>& spheres) {
    const World& w = b.world;
    std::map<std::string, int> found;   // the own items of the locations reached so far
    spheres.assign(work.locs.size(), kNoSphere);
    for (int round = 0;; round++) {
        Search s = explore(w, b.fixed, extra_of(w, found));
        bool any = false;
        for (size_t i = 0; i < work.locs.size(); i++) {
            if (spheres[i] != kNoSphere || ix[i] < 0 || !s.loc_access(ix[i])) continue;
            spheres[i] = round, any = true;
        }
        if (!any) break;
        for (size_t i = 0; i < work.locs.size(); i++)
            if (spheres[i] == round && work.locs[i].own && !work.locs[i].item.empty()) found[work.locs[i].item]++;
    }
}
}

std::map<std::string, int> held_items(const Store::Work& work) {
    return held_all(work.source, work.held, work.locs);
}

std::vector<Access> compute_access(const Bundle& b, const Store::Work& work) {
    const World& w = b.world;
    const std::vector<int> ix = world_index(w, work.locs);
    Search now = explore(w, b.fixed, extra_of(w, held_items(work)));
    std::vector<int> made;
    for (size_t i = 0; i < work.locs.size(); i++)
        if (work.locs[i].checked && ix[i] >= 0) made.push_back(ix[i]);
    reach_proven(w, now, made);
    std::vector<Access> access(work.locs.size(), Access::Unknown);
    for (size_t i = 0; i < work.locs.size(); i++) {
        if (work.locs[i].checked) access[i] = Access::Checked;
        else if (ix[i] >= 0) access[i] = now.loc_access(ix[i]) ? Access::Available : Access::Locked;
    }
    return access;
}

std::vector<int> compute_spheres(const Bundle& b, const Store::Work& work) {
    std::vector<int> spheres;
    spheres_of(b, work, world_index(b.world, work.locs), spheres);
    return spheres;
}
}
