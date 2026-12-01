// Archipelia: new file (no SoH counterpart). See lobby_files.h.
#include "lobby_files.h"

#include <utility>

#include "../net/base64.h"
#include "../net/sha256.h"

namespace Archipelia::Lobby {

using json = nlohmann::json;

FileFetch::FileFetch(StartedFile file, int seq) : mFile(std::move(file)), mSeq(seq) {
    if (mFile.size < 0 || mFile.size > kMaxBytes || mFile.sha256.empty()) {
        Fail("The lobby announced a file this client cannot take (" + mFile.name + ").");
    }
}

json FileFetch::Request() const {
    return EncodeFileGet(mFile.fileId, mSeq);
}

void FileFetch::Fail(const std::string& why) {
    mState = State::Failed;
    mError = why;
    mChunks.clear();
}

FileFetch::State FileFetch::Feed(const std::string& text) {
    if (mState != State::Running) {
        return mState;
    }
    const json j = json::parse(text, nullptr, false);
    if (!j.is_object() || !j.contains("type") || !j.at("type").is_string()) {
        return mState;
    }
    const std::string type = j.at("type").get<std::string>();
    const bool mine = j.contains("re") && j.at("re").is_number_integer() && j.at("re").get<int>() == mSeq;
    if (!mine) {
        return mState; // an answer to another request, or a broadcast
    }
    if (type == "error") {
        const std::string message = j.contains("message") && j.at("message").is_string() ? j.at("message").get<std::string>() : "";
        Fail("The lobby could not give the file: " + (message.empty() ? std::string("error") : message));
    } else if (type == "file.chunk") {
        if (!j.contains("offset") || !j.at("offset").is_number_integer() || !j.contains("data") || !j.at("data").is_string()) {
            Fail("The lobby sent a damaged file chunk.");
            return mState;
        }
        const int64_t offset = j.at("offset").get<int64_t>();
        std::string data;
        if (offset < 0 || !ap::base64_decode(j.at("data").get<std::string>(), data)) {
            Fail("The lobby sent a damaged file chunk.");
            return mState;
        }
        mReceived += static_cast<int64_t>(data.size());
        if (offset + static_cast<int64_t>(data.size()) > mFile.size || mReceived > mFile.size) {
            Fail("The lobby sent more bytes than the file it announced.");
            return mState;
        }
        mChunks[offset] = std::move(data);
    } else if (type == "file.done") {
        Finish(j.contains("sha256") && j.at("sha256").is_string() ? j.at("sha256").get<std::string>() : std::string());
    }
    return mState;
}

void FileFetch::Finish(const std::string& doneSha256) {
    std::string assembled;
    assembled.reserve(static_cast<size_t>(mFile.size));
    for (const auto& [offset, data] : mChunks) {
        if (offset != static_cast<int64_t>(assembled.size())) {
            Fail("The file " + mFile.name + " arrived with a gap or an overlap.");
            return;
        }
        assembled += data;
    }
    if (static_cast<int64_t>(assembled.size()) != mFile.size) {
        Fail("The file " + mFile.name + " arrived with the wrong size.");
        return;
    }
    const std::string sha = ap::sha256_hex(assembled);
    if (sha != mFile.sha256 || (!doneSha256.empty() && doneSha256 != mFile.sha256)) {
        Fail("The file " + mFile.name + " does not match its SHA-256. It was not used.");
        return;
    }
    mBytes = std::move(assembled);
    mChunks.clear();
    mState = State::Done;
}

} // namespace Archipelia::Lobby
