// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyMode.cpp (our own code): the resume
// edge cases (README "The member token and the resume path"). The state machine follows the protocol: a dead token
// ends the session (Failed) and is dropped. What the player sees, and the fresh join after resume-invalid, are decided here.
#include "lobby_mode_internal.h"

namespace Archipelia::Lobby::LobbyMode::Detail {

ModeState& S() {
    static ModeState state;
    return state;
}

std::string SeatKey(const LobbyRef& lobby) {
    if (lobby.ByToken()) {
        return IsJoinToken(lobby.joinToken) ? "token:" + lobby.joinToken.substr(0, 12) : std::string();
    }
    return NormalizeLobbyCode(lobby.code).value_or(std::string());
}

void Notice(const std::string& text) {
    ModeState& s = S();
    if (s.notices.size() >= 8) {
        s.notices.erase(s.notices.begin());
    }
    s.notices.push_back(text);
}

// resume-invalid (the server restarted, or forgot us): the token is already dropped; join again as a new member, once
// the room is not running. lobby-not-found / lobby-closed / refused after a seat was held: the lobby is gone or the
// host removed us, the seat is cleared and the player is told.
void HandleFailedSession(const LobbyView& view) {
    ModeState& s = S();
    if (view.phase != LobbyPhase::Failed || !view.failure || s.failureHandled) {
        return;
    }
    s.failureHandled = true;
    const std::string& code = view.failure->code;
    if (code == "resume-invalid") {
        if (s.freshRejoins >= 3) {
            Notice("Your saved seat is cleared. Joining again did not hold: press Join lobby to try once more.");
        } else {
            s.freshRejoins++;
            Notice("Your saved seat is cleared (the lobby server probably restarted). Joining again as a new member.");
            const JoinRequest again = s.last;
            if (!Start(again)) {
                Notice("Could not join again: " + s.error);
            }
        }
    } else if (s.hadSeat && (code == "lobby-not-found" || code == "lobby-closed")) {
        Notice("Your saved seat is cleared: this lobby code is closed or no longer exists on this server. Ask the host "
               "for the current code.");
    } else if (s.hadSeat && code == "refused") {
        Notice("Your saved seat is cleared: the host removed you from this lobby.");
    }
}

} // namespace Archipelia::Lobby::LobbyMode::Detail
