// Archipelia: our own items at locations the room has checked. The server sends only other players' items, so the ones
// checked there (/send_location, another copy of the save) are scouted and told to the host, which gives those this save
// has not done (host/archipelia/ap_owed.h).
#include "ap_bridge.h"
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
    // the server's own items (/send) take the spares from the front: ours take them from the back
    const size_t sent = std::count_if(items_.begin(), items_.end(), [&](const ReceivedItem& n) { return n.location == kLocationCheat && n.item == item; });
    std::vector<std::string> free;
    auto spare = sd_.spare.find(item);
    if (spare != sd_.spare.end())
        for (size_t i = spare->second.size(); i > sent; i--) free.push_back(spare->second[i - 1]);
    bool quiet = false;
    for (const auto& key : free) {
        known_.emplace(key, Entry{key, item, "your own, checked in the room"});
        quiet = quiet || sd_.quiet.count(key);
    }
    send('O', {std::to_string(location), joined(d->flags), joined(d->keys), joined(free), quiet ? "1" : "0"});
}
}  // namespace ap
