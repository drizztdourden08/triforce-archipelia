// Archipelia: bridge between Archipelago events and the host channel lines. Item and watch rules follow OOTRR's
// archipelago/ootrr/client.py.
#include "ap_bridge.h"
#include "../../../host/archipelia/ap_wire.h"   // P1: ap_wire_split / ap_wire_format (header-only, C99 and C++)
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace ap {
namespace {
std::string csv_ids(const std::vector<int64_t>& ids, size_t from, size_t to) {
    std::string s;
    for (size_t i = from; i < to; i++) { if (i > from) s += ','; s += std::to_string(ids[i]); }
    return s;
}
std::string csv(const std::vector<std::string>& v) {
    std::string s;
    for (size_t i = 0; i < v.size(); i++) { if (i) s += ','; s += v[i]; }
    return s;
}
}  // namespace

void Bridge::send(char kind, const std::vector<std::string>& fields) {
    std::vector<const char*> f;
    for (const auto& s : fields) f.push_back(s.c_str());
    char buf[AP_WIRE_LINE_MAX];
    size_t n = ap_wire_format(buf, sizeof buf, kind, (int)f.size(), f.data());
    if (!n) { sink_.console(std::string("a line of kind ") + kind + " was too long and was dropped"); return; }
    sink_.to_host(std::string(buf, n - 1));   // without the '\n'
}

void Bridge::send_ids(const std::set<int64_t>& ids) {
    std::vector<int64_t> v(ids.begin(), ids.end());
    for (size_t i = 0; i < v.size(); i += 200) send('A', {csv_ids(v, i, std::min(v.size(), i + 200))});
}

void Bridge::set_state(const std::string& s) {
    if (s == state_) return;
    state_ = s;
    sink_.game_state(s);
}

void Bridge::begin(const SlotData& sd, const std::set<int64_t>& checked, const std::set<int64_t>& missing) {
    sd_ = sd; checked_ = checked; missing_ = missing; total_ = (int)(checked.size() + missing.size());
    sent_.clear(); known_.clear(); items_.clear(); own_.clear(); lost_seen_ = 0;
    started_ = true; active_ = false; goal_ = false; state_.clear();
    std::vector<std::string> s{sd.seed_key, std::to_string(AP_WIRE_VERSION)};
    if (!label_[0].empty()) s.insert(s.end(), label_, label_ + 3);   // (the slot, the game, the room: kept with the save file's binding)
    send('S', s);
    scout_checked(checked);
}

void Bridge::set_label(const std::string& slot, const std::string& game, const std::string& room) {
    const std::string in[3] = {slot, game, room};
    for (int i = 0; i < 3; i++) {
        label_[i] = in[i];
        for (char& ch : label_[i]) if ((unsigned char)ch < 32) ch = ' ';   // (no tab or line end inside a field)
    }
}

void Bridge::end() {
    if (started_) send('X', {});
    started_ = active_ = false;
}

void Bridge::send_watch() {
    for (const Detect& d : sd_.detect) {
        if (checked_.count(d.id)) continue;
        send('L', {std::to_string(d.id), csv(d.flags), csv(d.keys)});
    }
    std::string given;   // the checks the game gives at a New Game: only our client can tell the room (the host sends them once, for a fresh save)
    for (int64_t id : sd_.start_checks)
        if (!checked_.count(id)) given += (given.empty() ? "" : ",") + std::to_string(id);
    if (!given.empty()) send('F', {given});
    send('E', {});
    active_ = true;
    send_new_records();
    for (const auto& [location, item] : own_) send_owed(location);
    send_ids(checked_);
}

void Bridge::send_new_records() {
    std::vector<LostItem> lost;
    for (const Entry& e : received_entries(items_, sd_.spare, &lost)) {
        if (e.nth >= 0) { send_server(e); continue; }
        known_[e.key] = e;
        if (!sent_.insert(e.key).second) continue;
        send('D', {e.key, sd_.quiet.count(e.key) ? "1" : "0"});
    }
    for (; lost_seen_ < lost.size(); lost_seen_++)
        sink_.console("The server sent " + sink_.item_name(lost[lost_seen_].item) + " that this room has no record for. It cannot be delivered.");
}

void Bridge::on_items(const std::vector<ReceivedItem>& items, int first_index) {
    if (first_index == 0) items_.clear();
    items_.insert(items_.end(), items.begin(), items.end());
    if (active_) send_new_records();
}

void Bridge::on_checked(const std::vector<int64_t>& ids) {
    std::set<int64_t> fresh;
    for (int64_t id : ids) if (checked_.insert(id).second) fresh.insert(id);
    if (active_ && !fresh.empty()) send_ids(fresh);
    if (started_) scout_checked(fresh);
}

void Bridge::on_reconnect(const std::set<int64_t>& checked) {
    if (!started_) return;
    checked_.insert(checked.begin(), checked.end());
    scout_checked(checked);
    // the server replays every item (index 0): sent_ keeps the records the host already has
    if (active_) { send_ids(checked_); send('R', {}); }
}

void Bridge::on_deathlink(const std::string& source) {
    if (active_) send('K', {source});
    else sink_.console("DeathLink: " + source + " died, but no linked save plays: Link was not killed.");
}
void Bridge::link(bool keep) { send('N', {keep ? "keep" : "fresh"}); }
void Bridge::pause(bool on) { send('P', {on ? "1" : "0"}); }
void Bridge::skip(const std::string& key, bool on) { send(on ? 'Z' : 'G', {key}); }

void Bridge::on_host_line(const std::string& line) {
    std::string copy = line;
    ApWireLine w;
    if (copy.empty() || !ap_wire_split(&copy[0], &w)) { sink_.console("A malformed line came from the game."); return; }
    auto f = [&](int i) { return i < w.n ? std::string(w.field[i]) : std::string(); };
    switch (w.kind) {
    case 'H':
        if (f(0) != std::to_string(AP_WIRE_VERSION)) sink_.console("The game side speaks wire version " + f(0) + ", this client " + std::to_string(AP_WIRE_VERSION) + ".");
        set_state(f(1));
        if (f(1) == "linked") { if (!active_) send_watch(); }
        else active_ = false;
        break;
    case 'C': {
        if (state_ != "linked") {   // (only a linked save, of this room's save file, has checks: design.md "Save files and rooms")
            sink_.console("A check came from a save that is not linked to this room. It was not sent.");
            break;
        }
        int64_t id = std::strtoll(f(0).c_str(), nullptr, 10);
        checked_.insert(id);
        sink_.location_checks({id});
        break;
    }
    case 'W':
        goal_ = true;
        sink_.goal();
        send('A', {"0"});
        break;
    case 'T': {
        auto it = known_.find(f(0));
        std::string name = it == known_.end() ? f(0) : sink_.item_name(it->second.item);
        sink_.console("Received " + name + (it == known_.end() ? "" : " (" + it->second.what + ")"));
        sink_.notice("Received " + name);
        break;
    }
    case 'B': sink_.console("The game took too long to take " + f(0) + ". Delivery was reset and will try again."); break;
    case 'M': sink_.console("This mod has no slot for record " + f(0) + ", so it is skipped."); break;
    case 'Y': sink_.deathlink_out(); break;
    case 'k': sink_.console(f(0) == "1" ? "DeathLink: Link died." : f(0) == "2" ? "DeathLink: Link was already down." : "DeathLink: could not be applied."); break;
    case 'I': sink_.console(f(0)); break;
    default: break;
    }
}
}  // namespace ap
