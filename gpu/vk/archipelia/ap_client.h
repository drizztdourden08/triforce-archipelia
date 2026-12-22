// Archipelia: the APClient (apclientpp) wrapper: connect, items, checks, goal, DeathLink tags, hints, data package.
// This header holds no apclientpp type, so it compiles without the library; ap_client.cpp needs apclient.hpp.
#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "ap_records.h"
#include "ap_service.h"

namespace ap {

// The one place for the Archipelago game identity (owner decision pending; today OOTRR's apworld name).
inline const char* const kGameName = "OOTRR";
constexpr int kItemsHandling = 0b101;   // as OOTRR: remote items, and our own items from the start

class ClientEvents {   // called on the service thread from Client::poll()
public:
    virtual ~ClientEvents() = default;
    virtual void on_slot_connected(const nlohmann::json& slot_data, const std::set<int64_t>& checked, const std::set<int64_t>& missing) = 0;
    virtual void on_refused(const std::vector<std::string>& reasons) = 0;
    virtual void on_items(const std::vector<ReceivedItem>& items, int first_index) = 0;
    virtual void on_slot_taken() = 0;                              // another client is on our slot too (ap_twin.h)
    virtual void on_checked(const std::vector<int64_t>& ids) = 0;
    virtual void on_scouted(const std::vector<ReceivedItem>& items) = 0;   // the reply to scout(): item, location, receiver
    virtual void on_print(const std::string& line) = 0;
    virtual void on_deathlink(const std::string& source) = 0;
    virtual void on_hints(const std::vector<HintRow>& rows) = 0;
    virtual void on_command_result(const std::string& line) = 0;   // the server's reply to a command we said (!hint_location)
    virtual void on_hint_points(int points, int cost) = 0;         // the slot's hint points and one hint's cost, at connect and at each RoomUpdate
    virtual void on_socket_error(const std::string& text) = 0;
    virtual void on_disconnected() = 0;
};

class Client {
public:
    Client(ClientEvents& events, const std::filesystem::path& data_package_dir);
    ~Client();
    void connect(const std::string& uri, const std::string& slot, const std::string& password, bool deathlink);
    void disconnect();
    void poll();
    bool slot_connected() const;
    void location_checks(const std::vector<int64_t>& ids);
    void scout(const std::vector<int64_t>& ids);   // LocationScouts, no hint made
    void goal();                              // StatusUpdate GOAL
    bool deathlink_bounce(const std::string& cause);   // false: not sent (not connected, or DeathLink off)
    void set_deathlink(bool on);              // ConnectUpdate of the tags
    void say(const std::string& text);
    std::string item_name(int64_t item) const;   // our game's data package
    std::string location_name(int64_t id) const; // our game's data package, empty when unknown
    int slot_number() const;                  // our slot's number in the room, 0 when not connected
    std::string alias() const;                // our slot's name as the room shows it
    std::set<std::string> same_game_players() const;   // the slot names of the room's players on our game

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
