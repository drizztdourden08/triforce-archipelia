// Archipelia: what the service needs from the lobby module (lobby/lobby_*.h and options/opt_*.h, P2b). The service
// codes against this port only; one adapter file (lobby/ port side, written with the lobby ports) implements it
// over the real lobby client. Tests use a fake.
#pragma once
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "ap_errors.h"
#include "ap_service.h"

namespace ap {

struct LobbyReport {
    Stage stage = Stage::Browsing;      // Browsing, Joining, Waiting, Ready, Fetching or Failed
    std::string status;                 // one line
    std::optional<ErrorInfo> error;     // set with Failed
    bool approval_needed = false;
    std::vector<LobbyRow> lobbies;
};

struct LobbyStarted {                   // lobby.started for our seat, our .apootrr already fetched and verified
    std::string server, slot, password; // the room to connect to
    std::string patch_name;             // file name written under <game>/archipelia/patches/
};

class LobbyPort {
public:
    virtual ~LobbyPort() = default;
    // paths and settings for this run; the seat's player YAML comes from the options module (name, game, preset,
    // settings_string, ootrr_plando: {}), seats from seats.json
    virtual void configure(const ApSettings& settings, const std::string& seats_json_path, const std::string& patches_dir) = 0;
    virtual void poll() = 0;
    virtual void browse(bool on) = 0;
    virtual void join(const std::string& url_or_code) = 0;
    // "<address>/<CODE>" of the seat saved by an earlier run (what a restart rejoins); empty when none, or when the seat
    // was joined by a token and has no code to rejoin by
    virtual std::string saved_seat() { return std::string(); }
    virtual void ready(bool on) = 0;
    virtual void leave() = 0;
    virtual LobbyReport report() const = 0;
    virtual std::optional<LobbyStarted> take_started() = 0;
};

std::unique_ptr<LobbyPort> make_lobby_port();   // defined by the lobby adapter (P2b side), not in this package
}
