// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyUploads.cpp (our own code).
#include "lobby_uploads.h"

#include <algorithm>
#include <utility>

#include "../net/base64.h"
#include "../net/sha256.h"

namespace Archipelia::Lobby {

std::string Sha256Hex(const void* data, size_t length) {
    return ap::sha256_hex(std::string(static_cast<const char*>(data), length));
}

std::string Base64Encode(const void* data, size_t length) {
    return ap::base64_encode(std::string(static_cast<const char*>(data), length));
}

UploadFile MakeUploadFile(UploadKind kind, std::string bytes) {
    UploadFile file;
    file.kind = kind;
    file.size = static_cast<int64_t>(bytes.size());
    file.sha256 = ap::sha256_hex(bytes);
    file.bytes = std::make_shared<const std::string>(std::move(bytes));
    return file;
}

std::optional<int64_t> ResumeOffset(const UploadFile& file, int64_t serverOffset) {
    if (serverOffset < 0 || serverOffset > file.size) {
        return std::nullopt;
    }
    return serverOffset;
}

ChunkCursor::ChunkCursor(UploadFile file, int64_t offset, int64_t chunkBytes)
    : mFile(std::move(file)), mOffset(std::max<int64_t>(offset, 0)), mChunkBytes(std::max<int64_t>(chunkBytes, 1)) {}

nlohmann::json ChunkCursor::Next() {
    const int64_t length = std::min(mChunkBytes, mFile.size - mOffset);
    const int64_t at = mOffset;
    mOffset += length;
    return EncodeUploadChunk(mFile.sha256, at,
                             ap::base64_encode(mFile.bytes->substr(static_cast<size_t>(at), static_cast<size_t>(length))));
}

} // namespace Archipelia::Lobby
