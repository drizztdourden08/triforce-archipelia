#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyUploads.h (our own code).
// Files the lobby asks for (`need`): the apworld and the player YAML. SHA-256 and base64 come from net/sha256.h and
// net/base64.h (portable; the SoH original used OpenSSL). The chunk cursor builds `upload.chunk` frames one at a time,
// so a 64 MiB world is never base64-encoded as a whole.

#ifdef __cplusplus

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>

#include "lobby_messages.h"

namespace Archipelia::Lobby {

// 64 lowercase hex characters.
std::string Sha256Hex(const void* data, size_t length);
// Standard alphabet with padding, as the protocol's `data` fields use it.
std::string Base64Encode(const void* data, size_t length);

struct UploadFile {
    std::string sha256;
    UploadKind kind = UploadKind::World;
    int64_t size = 0;
    std::shared_ptr<const std::string> bytes;
};

UploadFile MakeUploadFile(UploadKind kind, std::string bytes);

// Where to continue after `upload.ready`: the offset the server states, if it lies inside the file.
std::optional<int64_t> ResumeOffset(const UploadFile& file, int64_t serverOffset);

// Yields the `upload.chunk` frames of one file from a resume offset, in order and with no gap.
class ChunkCursor {
  public:
    ChunkCursor(UploadFile file, int64_t offset, int64_t chunkBytes);

    bool Done() const { return mOffset >= mFile.size; }
    int64_t Offset() const { return mOffset; } // bytes already yielded, counted from the file start
    nlohmann::json Next();                     // call only while !Done()

  private:
    UploadFile mFile;
    int64_t mOffset;
    int64_t mChunkBytes;
};

} // namespace Archipelia::Lobby

#endif // __cplusplus
