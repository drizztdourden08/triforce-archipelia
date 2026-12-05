#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyClient.h (our own code).
// The lobby client: LobbyTransport (ws_conn) + LobbySession (pure state machine). Everything runs on the thread that
// calls Pump() (the service thread, every 20 ms): the transport hands its events over there, Pump() feeds them to the
// session one at a time and carries out the effects, and an upload is streamed from Pump() a few chunks per call.
// The member token and the lobby code are never logged, and the frames are not logged at all.

#ifdef __cplusplus

#include <chrono>
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "lobby_files.h"
#include "lobby_session.h"
#include "lobby_transport.h"
#include "lobby_uploads.h"

namespace Archipelia::Lobby {

class LobbyClient {
  public:
    struct Config {
        std::string address;                   // host[:port], ws://... or wss://...
        std::shared_ptr<const HelloData> plan; // must have passed ValidateHello
        std::vector<UploadFile> files;         // every file the plan declares (world, YAML)
        bool preflight = true;                 // lobby.info before hello on a fresh join
        std::string pinnedFingerprint;         // SHA-256 hex of a certificate to trust, empty = trust on first use
        std::string resumeToken;               // secret: a saved member token, sent as hello.resume (skips lobby.info)
        std::string resumeMemberId;            // the member id that went with resumeToken
    };

    LobbyClient() = default;
    ~LobbyClient();
    LobbyClient(const LobbyClient&) = delete;
    LobbyClient& operator=(const LobbyClient&) = delete;

    // Start replaces a running session.
    void Start(Config config);
    // Runs the transport and the session, streams the upload. Cheap when nothing happened: call it every tick.
    void Pump();
    // Closes without a word to the lobby: the token and the saved seat stay.
    void Detach();
    // The player's own leave: sends `leave`, drops the token and closes.
    void Leave();

    LobbyView View() const;
    // The room to join, once per RoomReady effect (lobby.started, or room.status with a new address).
    std::optional<StartedRoom> TakeRoom();
    // The certificate fingerprint seen on the TLS connection, to remember as the pin (empty for ws://).
    std::string Fingerprint() const;
    bool LoopbackLobby() const { return mLoopback; }
    // The member token to save for resuming (secret: never log or show). Empty before welcome and after leaving.
    std::string Token() const { return mState.token; }
    // True once the token is dead or was dropped by leaving: the owner must delete its saved copy.
    bool ForgetToken() const { return mState.forgetToken; }
    // Asks the lobby for a file of the started room (file.get on the open connection). One fetch at a time; a new
    // one replaces the old. FetchState() is nullopt when none was asked; the bytes are checked against the announced
    // size and SHA-256 before Done.
    void FetchFile(const StartedFile& file);
    std::optional<FileFetch::State> FetchState() const;
    const FileFetch* Fetch() const { return mFetch ? &*mFetch : nullptr; }
    // Bytes of the file in flight that were handed to the socket.
    int64_t UploadSentBytes() const { return mSentBytes; }

  private:
    void OpenConnection();
    void Apply(Step step);
    void StartStream(const std::string& sha256, int64_t offset);
    void PumpStream();
    void CancelStream();

    LobbyState mState;
    Config mConfig;
    std::map<std::string, UploadFile> mFiles;
    std::string mPin;
    bool mLoopback = false;
    bool mReconnectPending = false;
    std::chrono::steady_clock::time_point mReconnectAt;
    std::deque<StartedRoom> mRooms;
    std::optional<ChunkCursor> mStream;
    std::optional<FileFetch> mFetch;
    int mFetchSeq = 1000; // above the session's own seq, so replies cannot be mixed up
    int64_t mSentBytes = 0;

    std::unique_ptr<LobbyTransport> mTransport;
};

} // namespace Archipelia::Lobby

#endif // __cplusplus
