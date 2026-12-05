// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyClient.cpp (our own code): the effect
// handling is kept; the io thread, the event queue and the Streamer are replaced by polling.
#include "lobby_client.h"

#include <utility>

namespace Archipelia::Lobby {

namespace {
constexpr int kChunksPerPump = 4; // about 1 MiB per 20 ms tick: an upload does not starve the other service work

// file.chunk and file.done answer a file.get; so does an error with the seq of that request.
bool IsFetchFrame(const std::string& text) {
    const nlohmann::json j = nlohmann::json::parse(text, nullptr, false);
    if (!j.is_object() || !j.contains("type") || !j.at("type").is_string()) {
        return false;
    }
    const std::string type = j.at("type").get<std::string>();
    return type == "file.chunk" || type == "file.done" || (type == "error" && j.contains("re") && j.at("re").is_number_integer() && j.at("re").get<int>() >= 1000);
}
}

LobbyClient::~LobbyClient() {
    mTransport.reset();
}

void LobbyClient::Start(Config config) {
    CancelStream();
    mTransport.reset();
    mConfig = std::move(config);
    mFiles.clear();
    for (const UploadFile& file : mConfig.files) {
        mFiles[file.sha256] = file;
    }
    mPin = mConfig.pinnedFingerprint;
    const std::optional<LobbyAddress> address = ParseLobbyAddress(mConfig.address);
    mLoopback = address && IsLoopbackHost(address->host);
    mReconnectPending = false;
    mRooms.clear();
    mSentBytes = 0;
    mFetch.reset();
    mState = NewSession(mConfig.plan, mConfig.preflight);
    mState.token = mConfig.resumeToken; // a saved seat: OnConnected sends hello with it instead of lobby.info
    mState.memberId = mConfig.resumeMemberId;

    TransportEvents events;
    events.onOpen = [this] {
        if (mPin.empty() && mTransport) {
            mPin = mTransport->Fingerprint(); // trust on first use: later reconnects must see the same certificate
        }
        Apply(OnConnected(mState));
    };
    events.onText = [this](const std::string& text) {
        if (mFetch && mFetch->state() == FileFetch::State::Running && IsFetchFrame(text)) {
            mFetch->Feed(text);
            return;
        }
        const ParseOutcome parsed = ParseServerMessage(text);
        if (parsed.kind == ParseOutcome::Kind::Message) {
            Apply(Reduce(mState, parsed.message));
        } else if (parsed.kind == ParseOutcome::Kind::Invalid) {
            Apply(OnBadFrame(mState, parsed.problem));
        }
    };
    events.onClosed = [this](const TransportClose& info) {
        CancelStream();
        if (!info.certRejected.empty()) {
            Problem problem;
            problem.code = "tls-certificate-rejected";
            problem.message = info.certRejected;
            Apply(Abort(mState, std::move(problem)));
        } else {
            Apply(OnClosed(mState, info.code, info.opened));
        }
    };
    mTransport = std::make_unique<LobbyTransport>(std::move(events));
    OpenConnection();
}

void LobbyClient::OpenConnection() {
    if (mTransport) {
        CancelStream();
        mTransport->Connect(mConfig.address, mPin);
    }
}

void LobbyClient::Pump() {
    if (mTransport) {
        mTransport->Poll();
    }
    PumpStream();
    if (mReconnectPending && std::chrono::steady_clock::now() >= mReconnectAt) {
        mReconnectPending = false;
        OpenConnection();
    }
}

void LobbyClient::Apply(Step step) {
    mState = std::move(step.state);
    for (const Effect& effect : step.effects) {
        switch (effect.kind) {
            case Effect::Kind::Send:
                if (mTransport) {
                    mTransport->Send(effect.frame.dump());
                }
                break;
            case Effect::Kind::StreamUpload:
                StartStream(effect.sha256, effect.offset);
                break;
            case Effect::Kind::ReconnectIn:
                mReconnectPending = true;
                mReconnectAt = std::chrono::steady_clock::now() + std::chrono::seconds(effect.delaySec);
                break;
            case Effect::Kind::Close:
                CancelStream();
                mReconnectPending = false;
                if (mTransport) {
                    mTransport->Close();
                }
                break;
            case Effect::Kind::RoomReady:
                if (mState.room) {
                    mRooms.push_back(*mState.room);
                }
                break;
        }
    }
}

void LobbyClient::StartStream(const std::string& sha256, int64_t offset) {
    const auto file = mFiles.find(sha256);
    if (file == mFiles.end() || !mTransport) {
        return;
    }
    const std::optional<int64_t> from = ResumeOffset(file->second, offset);
    if (!from) {
        return;
    }
    const int64_t chunk = mState.limits.chunkBytes > 0 ? mState.limits.chunkBytes : Limits().chunkBytes;
    mStream.emplace(file->second, *from, chunk);
    mSentBytes = *from;
}

void LobbyClient::PumpStream() {
    for (int i = 0; i < kChunksPerPump && mStream && mTransport; ++i) {
        if (mStream->Done()) {
            mStream.reset();
            return;
        }
        mTransport->Send(mStream->Next().dump());
        mSentBytes = mStream->Offset();
    }
}

void LobbyClient::FetchFile(const StartedFile& file) {
    mFetch.emplace(file, ++mFetchSeq);
    if (mFetch->state() == FileFetch::State::Running && mTransport) {
        mTransport->Send(mFetch->Request().dump());
    }
}

std::optional<FileFetch::State> LobbyClient::FetchState() const {
    if (!mFetch) {
        return std::nullopt;
    }
    return mFetch->state();
}

void LobbyClient::CancelStream() {
    mStream.reset();
}

void LobbyClient::Detach() {
    Apply(Lobby::Detach(mState));
}

void LobbyClient::Leave() {
    Apply(Lobby::Leave(mState)); // the free function, not this member
}

LobbyView LobbyClient::View() const {
    return ViewOf(mState);
}

std::optional<StartedRoom> LobbyClient::TakeRoom() {
    if (mRooms.empty()) {
        return std::nullopt;
    }
    StartedRoom room = std::move(mRooms.front());
    mRooms.pop_front();
    return room;
}

std::string LobbyClient::Fingerprint() const {
    return mTransport ? mTransport->Fingerprint() : std::string();
}

} // namespace Archipelia::Lobby
