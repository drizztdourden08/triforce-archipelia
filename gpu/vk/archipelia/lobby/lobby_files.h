#pragma once

// Archipelia: new file (no SoH counterpart; the SoH client has no patch download). Design 2c of docs/archipelia/design.md:
// when `lobby.started` lists a file for our slot, the client asks for it with `file.get` and receives `file.chunk`
// frames (base64 `data` at an `offset`) and a closing `file.done` (sha256), all answering the seq of the request.
// FileFetch collects them, in any order, and gives the bytes only when the size and the SHA-256 both match what the
// lobby announced. Pure code: no I/O. The caller writes the file (<game>/archipelia/patches/<name>).

#ifdef __cplusplus

#include <cstdint>
#include <map>
#include <string>

#include "lobby_server_messages.h"

namespace Archipelia::Lobby {

class FileFetch {
  public:
    enum class State { Running, Done, Failed };
    static constexpr int64_t kMaxBytes = 256 * 1024 * 1024; // a patch file is far smaller; refuse a runaway announcement

    // `seq` is the seq of the file.get this fetch sends (the replies carry it as `re`).
    FileFetch(StartedFile file, int seq);

    nlohmann::json Request() const; // the file.get frame to send
    // One text frame of the lobby. Frames of other requests are ignored. Returns the state after it.
    State Feed(const std::string& text);

    State state() const { return mState; }
    const StartedFile& file() const { return mFile; }
    const std::string& bytes() const { return mBytes; } // valid when Done
    const std::string& error() const { return mError; } // valid when Failed

  private:
    void Fail(const std::string& why);
    void Finish(const std::string& doneSha256);

    StartedFile mFile;
    int mSeq;
    State mState = State::Running;
    std::map<int64_t, std::string> mChunks; // offset -> decoded bytes
    int64_t mReceived = 0;
    std::string mBytes;
    std::string mError;
};

} // namespace Archipelia::Lobby

#endif // __cplusplus
