// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbySessionInternal.h (our own code).
#pragma once

// Shared by lobby_session.cpp (lifecycle, dispatch), lobby_sessionmessages.cpp (connection and lobby messages) and
// lobby_sessionuploads.cpp (upload messages). Not for other code.

#ifdef __cplusplus

#include <string>
#include <vector>

#include "lobby_session.h"

namespace Archipelia::Lobby::Detail {

inline constexpr int kUploadRetries = 1; // hash mismatch: send the file once more

bool IsTerminal(LobbyPhase phase);
void Emit(Step& s, nlohmann::json frame);
void Order(Step& s, Effect::Kind kind, int delaySec = 0);
int Seq(LobbyState& st);
Problem ProblemOf(const ErrorMsg& m);
// Ends the session and closes the socket, never sending `leave`. forget = the server said the stored token is useless.
void Fail(Step& s, Problem problem, bool forget);
// Phase follows from the facts: what is left to upload, then the admission.
void Settle(LobbyState& st);
void SendHello(Step& s);
// lobby_session_log.cpp: the hello and the server's answer in the game's log.
void LogHello(const HelloData& plan);
void LogWelcome(const Welcome& m);
void LogError(const ErrorMsg& m);
// `ready` is advisory: sent once per connection, when there is nothing left to wait for on our side.
void MaybeReady(Step& s);

// A client uploads exactly the hashes of the last `need`, in that order. A hash we never declared is skipped.
void QueueUploads(LobbyState& st, const std::vector<std::string>& need);
void StartUploads(Step& s);
// An error that belongs to the file in flight (its upload.begin seq, or a hash mismatch): true when it was handled.
bool HandleUploadError(Step& s, const ErrorMsg& m);

// One transition per server message type (Reduce in lobby_session.cpp dispatches to them).
void OnInfoReply(Step& s, const InfoReply& m);
void OnWelcome(Step& s, const Welcome& m);
void OnError(Step& s, const ErrorMsg& m);
void OnAdmission(Step& s, const AdmissionMsg& m);
void OnLobbyState(Step& s, const LobbyStateMsg& m);
void OnProgress(Step& s, const ProgressMsg& m);
void OnStarted(Step& s, const StartedMsg& m);
void OnLobbyFailed(Step& s, const FailedMsg& m);
void OnRoomStatus(Step& s, const RoomStatusMsg& m);
void OnSlotsOk(Step& s, const SlotsOkMsg& m);
void OnUploadReady(Step& s, const UploadReadyMsg& m);
void OnUploadDone(Step& s, const UploadDoneMsg& m);

} // namespace Archipelia::Lobby::Detail

#endif // __cplusplus
