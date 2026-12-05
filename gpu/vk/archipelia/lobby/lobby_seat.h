#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbySeat.h (our own code). The SoH
// original kept the seat in CVars; here it is one small JSON file (seat.json under <game>/archipelia/, the path comes
// from ap_service via SetFile).
// The saved seat: the member token the lobby gave us, kept so a restart can resume it (hello.resume). The token is
// bound to the address and the lobby code it was issued for, so a changed address or code never sends it somewhere
// else. It is a secret: never logged or shown. Service thread only.

#ifdef __cplusplus

#include <string>

namespace Archipelia::Lobby::Seat {

struct SavedSeat {
    std::string token;
    std::string memberId;
    std::string address;
    std::string code; // normalized, or "token:<12 characters>" for a lobby joined by its token
    std::string joinToken; // the full join token behind a "token:" code, so a restart can rejoin it; else empty
    std::string name; // the lobby's name, so the panel after a restart reads as before it (empty in an old file)
};

// Where the seat file lives. Until it is called nothing is read or written (Matching finds no seat).
void SetFile(const std::string& path);

// The seat saved for this address and (normalized) code, else one with an empty token.
SavedSeat Matching(const std::string& address, const std::string& normalizedCode);

// The saved seat whatever its address and code (a resume after a restart rejoins it); an empty token when none.
SavedSeat Current();

// Writes the seat when it differs from what was last written (or read by Remember).
void Save(const std::string& token, const std::string& memberId, const std::string& address,
          const std::string& normalizedCode, const std::string& joinToken = std::string(),
          const std::string& name = std::string());

// Tells Save what a started session already holds, so that it writes only on a change.
void Remember(const std::string& token, const std::string& memberId);

// Deletes the saved seat, if there is one. True when there was one (the caller logs why).
bool Forget();

} // namespace Archipelia::Lobby::Seat

#endif // __cplusplus
