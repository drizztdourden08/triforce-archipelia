// Archipelia: the lobby port's adapter class (ap_lobby_port.h), shared by lobby_port.cpp (session and report),
// lobby_port_browse.cpp (the Join step's lists, check and seat) and lobby_port_join.cpp (joining and the patch fetch).
// Service thread only.
#pragma once
#include <optional>
#include <string>

#include "../ap_errors.h"
#include "../ap_lobby_port.h"
#include "lobby_port_report.h"
#include "lobby_session.h"
#include "lobby_sources.h"

namespace ap {
namespace L = Archipelia::Lobby;

class LobbyPortImpl : public LobbyPort {
public:
    void configure(const ApSettings& settings, const std::string& seats_json_path, const std::string& patches_dir) override;
    void poll() override;
    void browse(bool on) override;
    void target(const LobbyTarget& t) override;
    void join(const std::string& url_or_code) override;
    void join_target(const LobbyTarget& t) override;
    void forget_seat() override;
    std::string saved_seat() override;
    void leave() override;
    void detach() override;
    LobbyReport report() const override;
    std::optional<LobbyStarted> take_started() override;

private:
    L::Where Where() const;
    L::Detect Detect() const;
    L::LobbyRef TargetRef() const;
    void RefreshSeat();
    void EndSession();
    void Browse();
    void Begin(const std::string& address, const L::LobbyRef& lobby, const std::string& seat);
    void OnRoom(const L::StartedRoom& room);
    void PumpFetch();
    void NoteRoomStopped(bool stopped);

    ApSettings settings_;
    std::string seats_, patches_, address_, server_, notice_, patch_name_;
    bool browsing_ = false, joined_ = false, fetching_ = false, room_stopped_ = false, saved_seat_ = false, scanning_ = false;
    std::string seat_name_, seat_server_;   // the saved seat's lobby name and address, read when it is looked up
    std::string scan_error_;
    LobbyTarget target_;
    BrowseView browse_;
    std::optional<ErrorInfo> failure_;
    std::optional<LobbyStarted> started_;
    L::StartedRoom room_;
    L::StartedFile patch_file_;
};

ErrorInfo OwnError(const std::string& code, const std::string& message);   // lobby_port.cpp
}
