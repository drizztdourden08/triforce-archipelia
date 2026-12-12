// Archipelia: what the game reported for the room it is in: its checks and the goal. They are kept for as long as the process
// plays that room, so each connection of the slot sends what the server lacks: the checks made while nothing was connected,
// and those written to a connection that was already dead and had not been noticed (I-110).
#pragma once
#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace ap {
struct Reported {
    std::string room;          // the seed and the slot they belong to
    std::set<int64_t> ids;
    bool goal = false;

    /// Another seed or slot: nothing of the one before goes to it
    void enter(const std::string& key) {
        if (key != room) ids.clear(), goal = false, room = key;
    }
    void add(const std::vector<int64_t>& more) { ids.insert(more.begin(), more.end()); }
    std::vector<int64_t> lacking(const std::set<int64_t>& server) const {
        std::vector<int64_t> out;
        for (int64_t id : ids) if (!server.count(id)) out.push_back(id);
        return out;
    }
};
}
