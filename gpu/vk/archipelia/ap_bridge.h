// Archipelia: the glue between Archipelago events and the host channel lines (design 2b/2c). Pure logic: no network,
// no OS, no apclientpp types, so the tests drive it with scripted events. Rules from OOTRR's client.py (see ap_records).
#pragma once
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>
#include "ap_records.h"
#include "ap_slotdata.h"

namespace ap {

class BridgeSink {   // what the bridge needs from the world around it
public:
    virtual ~BridgeSink() = default;
    virtual void to_host(const std::string& line) = 0;                 // one down line, no '\n'
    virtual void console(const std::string& text) = 0;
    virtual void notice(const std::string& text) = 0;                  // toast
    virtual void location_checks(const std::vector<int64_t>& ids) = 0; // LocationChecks
    virtual void scout(const std::vector<int64_t>& ids) = 0;           // LocationScouts: answered by on_scouted
    virtual void goal() = 0;                                           // StatusUpdate GOAL
    virtual void deathlink_out() = 0;                                  // DeathLink bounce
    virtual void game_state(const std::string& state) = 0;             // H's state, on every change
    virtual std::string item_name(int64_t item) = 0;                       // received items are always of our game
};

class Bridge {
public:
    explicit Bridge(BridgeSink& sink) : sink_(sink) {}

    // slot connected: S out, then wait for H. `missing` are the locations the server still lacks.
    void begin(const SlotData& sd, const std::set<int64_t>& checked, const std::set<int64_t>& missing);
    // what S carries after the seed when slot is not empty: the slot, the game, the room (the host keeps them with the save
    // file's binding). Set before begin
    void set_label(const std::string& slot, const std::string& game, const std::string& room);
    void end();                                                        // X out, forget the session
    void on_items(const std::vector<ReceivedItem>& items, int first_index);   // items_received (index 0 restarts the list)
    void on_checked(const std::vector<int64_t>& ids);                  // the server's checked list grew: A
    void on_reconnect(const std::set<int64_t>& checked);               // slot connected again: A and R
    void on_deathlink(const std::string& source);                      // K
    // LocationInfo of checked locations (item, location, receiving player): our own items (`mine`) go down as O
    void on_scouted(const std::vector<ReceivedItem>& items, int mine);
    void on_host_line(const std::string& line);                        // H C W T B M Y k I
    void link(bool keep);                                              // N keep|fresh
    void pause(bool on);                                               // P
    void skip(const std::string& key, bool on);                        // Z / G

    bool started() const { return started_; }
    bool active() const { return active_; }                            // the watch list went down
    const std::string& game_state() const { return state_; }
    int checked() const { return (int)checked_.size(); }
    int total() const { return total_; }
    bool goal_reached() const { return goal_; }

private:
    void send(char kind, const std::vector<std::string>& fields);
    void send_ids(const std::set<int64_t>& ids);
    void send_watch();
    void send_new_records();
    void scout_checked(const std::set<int64_t>& ids);   // ap_bridge_owed.cpp
    void send_owed(int64_t location);
    void send_server(const Entry& e);                   // ap_bridge_owed.cpp: a /send item, as V
    void set_state(const std::string& s);

    BridgeSink& sink_;
    SlotData sd_;
    std::set<int64_t> checked_;
    std::vector<ReceivedItem> items_;
    std::map<std::string, Entry> known_;   // record key -> entry, for the notices
    std::set<std::string> sent_;           // record keys already sent as D
    std::set<int64_t> missing_;
    std::map<int64_t, int64_t> own_;       // checked location -> the item of our own it holds
    std::string state_;
    std::string label_[3];
    int total_ = 0;
    size_t lost_seen_ = 0;
    bool started_ = false, active_ = false, goal_ = false;
};
}
