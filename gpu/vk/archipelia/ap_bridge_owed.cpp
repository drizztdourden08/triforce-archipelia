// Archipelia: our own items at locations the room has checked. The server sends only other players' items, so the ones
// checked there (/send_location, another copy of the save) are scouted and told to the host, which gives those this save
// has not done (host/archipelia/ap_owed.h).
#include "ap_bridge.h"
#include "ap_detect_extra.h"
#include <algorithm>

namespace ap {
namespace {
std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ",") + x;
    return s;
}
}  // namespace

void Bridge::scout_checked(const std::set<int64_t>& ids) {
    std::vector<int64_t> ask;
    for (const Detect& d : sd_.detect)   // (a check the game gives at a New Game is in every save already)
        if (ids.count(d.id) && std::find(sd_.start_checks.begin(), sd_.start_checks.end(), d.id) == sd_.start_checks.end()) ask.push_back(d.id);
    if (!ask.empty()) sink_.scout(ask);
}

void Bridge::on_scouted(const std::vector<ReceivedItem>& items, int mine) {
    if (!started_) return;
    for (const ReceivedItem& n : items) {
        if (n.player != mine) continue;
        own_[n.location] = n.item;
        if (active_) send_owed(n.location);
    }
}

void Bridge::send_owed(int64_t location) {
    const int64_t item = own_[location];
    auto d = std::find_if(sd_.detect.begin(), sd_.detect.end(), [&](const Detect& x) { return x.id == location; });
    if (d == sd_.detect.end()) return;
    // our own take the spares from the back, the server's from the front: the host allots them (ap_owed.h)
    std::vector<std::string> cands;
    auto spare = sd_.spare.find(item);
    if (spare != sd_.spare.end()) cands.assign(spare->second.rbegin(), spare->second.rend());
    bool quiet = false;
    for (const auto& key : cands) {
        known_.emplace(key, Entry{key, item, "your own, checked in the room"});
        quiet = quiet || sd_.quiet.count(key);
    }
    // only a chest's flag, or a cow's or scrub's of ap_detect_extra.cpp, is known to stop the game giving it again
    const bool chest = d->keys.empty() && d->flags.size() == 1 && d->flags[0].rfind("IsTreasureBoxOpen.", 0) == 0;
    send('O', {std::to_string(location), joined(d->flags), joined(d->keys), joined(cands), quiet ? "1" : "0",
               chest ? d->flags[0] : extra_mark_flag(d->flags), sink_.item_name(item)});
}

void Bridge::send_server(const Entry& e) {
    const int64_t id = -(e.item * 1000 + e.nth + 1);
    if (!sent_.insert("server " + std::to_string(id)).second) return;
    const std::vector<std::string>& cands = sd_.spare[e.item];
    bool quiet = false;
    for (const auto& key : cands) {
        known_.emplace(key, Entry{key, e.item, e.what});
        quiet = quiet || sd_.quiet.count(key);
    }
    send('V', {std::to_string(id), joined(cands), quiet ? "1" : "0", sink_.item_name(e.item)});
}
}  // namespace ap
