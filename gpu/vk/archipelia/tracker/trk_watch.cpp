// Archipelia: the Tracker's local watch, renderer half (see trk_watch.h)
#include "trk_watch.h"
#include "trk_world.h"
#include <atomic>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <set>
#include <string>
#include <vector>
#include "../../../../host/archipelia/ap_wire.h"
#include "../ap_detect_extra.h"
#include "../ap_slotdata.h"
#include "trk_refresh.h"
#include "trk_store.h"

namespace ap::trk {
namespace {
std::mutex mu;
std::deque<unsigned char> down;   // whole lines, each ended by '\n'
std::vector<std::string> names;   // by the index the lines carry
std::set<int> on;                 // the indexes the host says are set
uint64_t seed_gen = 0;
std::string up;                   // the host line being received (game thread only)
std::atomic<int> active{0};

void send_locked(char kind, const std::vector<std::string>& fields) {
    std::vector<const char*> f;
    for (const std::string& s : fields) f.push_back(s.c_str());
    char out[AP_WIRE_LINE_MAX];
    const size_t n = ap_wire_format(out, sizeof out, kind, (int)f.size(), f.data());
    down.insert(down.end(), out, out + n);   // (0 bytes when a field cannot go: that location is not watched)
}

std::string csv(const std::vector<std::string>& v) {
    std::string out;
    for (const std::string& s : v) out += (out.empty() ? "" : ",") + s;
    return out;
}

/// the room's rules, as if this seed were a room: slot_data's `detect` and `ids` with our indexes for ids
SlotData detect_of(const Bundle& b, const std::vector<std::string>& by_index) {
    nlohmann::json ids = nlohmann::json::object();
    std::set<int64_t> all;
    for (size_t i = 0; i < by_index.size(); i++) ids[by_index[i]] = (int64_t)i, all.insert((int64_t)i);
    SlotData sd;
    std::string error;
    parse_slot_data({{"detect", b.detect}, {"ids", ids}}, sd, error);
    add_extra_detect(sd, all, [&](int64_t i) { return i >= 0 && i < (int64_t)by_index.size() ? by_index[i] : std::string(); });
    return sd;
}
}

void watch_open(uint64_t gen, const Bundle& b) {
    std::vector<std::string> by_index;
    for (int l : b.free) by_index.push_back(b.world.loc_name[l]);
    const SlotData sd = detect_of(b, by_index);
    std::lock_guard<std::mutex> lk(mu);
    if (store().gen() != gen) return;   // (another seed began meanwhile: its watch_close came or comes after this)
    down.clear(), on.clear();
    names = std::move(by_index), seed_gen = gen;
    send_locked('B', {});
    for (const Detect& d : sd.detect) send_locked('L', {std::to_string(d.id), csv(d.flags), csv(d.keys)});
    send_locked('E', {});
    active.store(1, std::memory_order_relaxed);
}

void watch_close() {
    std::lock_guard<std::mutex> lk(mu);
    active.store(0, std::memory_order_relaxed);
    down.clear(), on.clear(), names.clear();
}

int watch_take_down() {
    std::lock_guard<std::mutex> lk(mu);
    if (down.empty()) return 0;
    const int b = down.front();
    down.pop_front();
    return b;
}

int watch_active() { return active.load(std::memory_order_relaxed); }

void watch_put_up(int byte) {
    if (byte < 1 || byte > 255) return;
    if (byte != '\n') { if (up.size() < AP_WIRE_LINE_MAX) up += (char)byte; return; }
    std::string line;
    line.swap(up);
    ApWireLine w;
    if (!ap_wire_split(line.data(), &w) || (w.kind != 'C' && w.kind != 'U') || w.n < 1) return;
    std::set<std::string> checked;
    uint64_t gen;
    {
        std::lock_guard<std::mutex> lk(mu);
        for (const char* p = w.field[0]; *p;) {
            char* end;
            const long i = std::strtol(p, &end, 10);
            if (end == p) break;
            if (i >= 0 && i < (long)names.size()) w.kind == 'C' ? (void)on.insert((int)i) : (void)on.erase((int)i);
            p = *end == ',' ? end + 1 : end;
        }
        for (int i : on) checked.insert(names[i]);
        gen = seed_gen;
    }
    store().set_checked_names(gen, checked);
    refresher().poke();
}
}
