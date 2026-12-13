// Archipelia: the Tracker's rows filtered and grouped (see trk_view.h)
#include "trk_view.h"
#include <algorithm>
#include <map>
#include <string>
#include "trk_shown_name.h"

namespace ap::trk {
Counts count(const std::vector<Loc>& locs) {
    Counts n;
    for (const Loc& l : locs) {
        n.total++;
        if (l.access == Access::Checked) n.checked++;
        else if (l.access == Access::Available) n.available++;
        else if (l.access == Access::Locked) n.locked++;
    }
    return n;
}

const char* filter_name(Filter f) {
    switch (f) {
    case Filter::Available: return "Available";
    case Filter::Locked: return "Locked";
    case Filter::Checked: return "Checked";
    default: return "All";
    }
}

const char* group_name(Group g) { return g == Group::Region ? "Region" : "Sphere"; }

bool passes(const Loc& l, Filter f) {
    switch (f) {
    case Filter::Available: return l.access == Access::Available;
    case Filter::Locked: return l.access == Access::Locked;
    case Filter::Checked: return l.access == Access::Checked;
    default: return true;
    }
}

namespace {
constexpr int kOtherWorlds = 1 << 30;   // (the sphere-less: sorted last)

std::string sphere_title(int key) { return key == kOtherWorlds ? "Needs items from other worlds" : "Sphere " + std::to_string(key); }
}

std::vector<Section> sections(const std::vector<Loc>& locs, Filter f, Group g) {
    std::vector<Section> out;
    if (g == Group::Sphere) {
        std::map<int, Section> by;
        for (int i = 0; i < (int)locs.size(); i++) {
            const Loc& l = locs[i];
            const int key = l.sphere == kNoSphere ? kOtherWorlds : l.sphere;
            Section& s = by[key];
            s.total++, s.checked += l.checked;
            if (passes(l, f)) s.rows.push_back(i);
        }
        for (auto& [key, s] : by)
            if (!s.rows.empty()) s.title = sphere_title(key), out.push_back(std::move(s));
    } else {
        std::map<std::string, Section> by;
        for (int i = 0; i < (int)locs.size(); i++) {
            const Loc& l = locs[i];
            Section& s = by[l.area.empty() ? std::string("Other") : l.area];
            s.total++, s.checked += l.checked;
            if (passes(l, f)) s.rows.push_back(i);
        }
        for (auto& [title, s] : by)
            if (!s.rows.empty()) s.title = title, out.push_back(std::move(s));
    }
    for (Section& s : out)
        std::stable_sort(s.rows.begin(), s.rows.end(), [&](int a, int b) { return shown_name(locs[a].name) < shown_name(locs[b].name); });
    return out;
}
}
