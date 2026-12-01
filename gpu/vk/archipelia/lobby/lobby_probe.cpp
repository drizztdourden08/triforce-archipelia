// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyProbe.cpp (our own code): the same
// answers and failure codes; the mutex and the io thread are gone, Result() polls.
#include "lobby_probe.h"

#include <utility>

namespace Archipelia::Lobby {

using Clock = std::chrono::steady_clock;

void LobbyProbe::Finish(ProbeResult next) {
    if (mResult.state != ProbeResult::State::Running) {
        return;
    }
    mResult = std::move(next);
    if (mTransport) {
        mTransport->Close();
    }
}

void LobbyProbe::Fail(const std::string& code, const std::string& message, const std::string& field) {
    ProbeResult next;
    next.state = ProbeResult::State::Failed;
    next.failure.code = code;
    next.failure.message = message;
    next.failure.field = field;
    Finish(std::move(next));
}

void LobbyProbe::Text(const std::string& text) {
    ProbeOutcome outcome = ParseProbeFrame(text);
    ProbeResult next;
    switch (outcome.kind) {
        case ProbeOutcome::Kind::Browse:
        case ProbeOutcome::Kind::Info:
            next.state = ProbeResult::State::Done;
            next.answer = std::move(outcome);
            Finish(std::move(next));
            return;
        case ProbeOutcome::Kind::Error:
            // A server older than 1.5.0 does not know lobby.browse: bad-message, fatal, close 4400.
            if (mBrowse && outcome.error.code == "bad-message") {
                Fail("browse-unsupported", outcome.error.message);
            } else {
                Fail(outcome.error.code, outcome.error.message, outcome.error.field);
            }
            return;
        case ProbeOutcome::Kind::Invalid:
            Fail("bad-frame", "The server sent a message this client could not read (" + outcome.problem + ").");
            return;
        case ProbeOutcome::Kind::Ignored:
            return; // something else before the answer
    }
}

void LobbyProbe::Closed(const TransportClose& info) {
    if (!info.certRejected.empty()) {
        Fail("tls-certificate-rejected", info.certRejected);
    } else if (mBrowse && info.code == 4400) {
        Fail("browse-unsupported", "This server does not know lobby.browse.");
    } else if (info.opened) {
        Fail("closed-early", "The server closed the connection before it answered.");
    } else {
        Fail("connection-failed", "Could not connect to the lobby server.");
    }
}

void LobbyProbe::Begin(const std::string& address, nlohmann::json question, bool browse) {
    mBrowse = browse;
    mQuestion = std::move(question);
    mStarted = Clock::now();
    TransportEvents events;
    events.onOpen = [this] {
        if (mTransport) {
            mTransport->Send(mQuestion.dump());
        }
    };
    events.onText = [this](const std::string& text) { Text(text); };
    events.onClosed = [this](const TransportClose& info) { Closed(info); };
    mTransport = std::make_unique<LobbyTransport>(std::move(events));
    mTransport->Connect(address, std::string());
}

std::unique_ptr<LobbyProbe> LobbyProbe::Browse(const std::string& address) {
    std::unique_ptr<LobbyProbe> probe(new LobbyProbe());
    probe->Begin(address, EncodeLobbyBrowse(1), true);
    return probe;
}

std::unique_ptr<LobbyProbe> LobbyProbe::Info(const std::string& address, const LobbyRef& lobby) {
    std::unique_ptr<LobbyProbe> probe(new LobbyProbe());
    probe->Begin(address, EncodeLobbyInfo(lobby, 1), false);
    return probe;
}

ProbeResult LobbyProbe::Result() {
    if (mResult.state == ProbeResult::State::Running && mTransport) {
        mTransport->Poll();
    }
    if (mResult.state == ProbeResult::State::Running && Clock::now() - mStarted >= std::chrono::milliseconds(kTimeoutMs)) {
        Fail("probe-timeout", "The server did not answer in time.");
    }
    return mResult;
}

} // namespace Archipelia::Lobby
