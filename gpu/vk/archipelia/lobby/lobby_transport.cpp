// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyTransport.cpp (our own code): the
// candidate list (wss then ws), the opened flag and the rejection rule are kept; the socket is net/ws_conn.
#include "lobby_transport.h"

#include <algorithm>
#include <cctype>
#include <memory>
#include <stdexcept>
#include <utility>

#include "../net/ws_conn.h"
#include "lobby_messages.h"

namespace Archipelia::Lobby {

namespace {

std::string Lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool IsCertFailure(const std::string& reason) {
    return reason == "tls-certificate-rejected" || reason.find("certificate") != std::string::npos;
}

} // namespace

struct LobbyTransport::Impl {
    TransportEvents events;
    std::unique_ptr<ap::net::WsConn> conn;
    std::vector<LobbyAddress> candidates;
    size_t nextCandidate = 0;
    std::string pin;
    std::string lastFingerprint;
    bool currentIsTls = false;
    bool opened = false;
    bool active = false;

    explicit Impl(TransportEvents e) : events(std::move(e)) {}

    void Finish(const std::string& rejected) {
        TransportClose info;
        info.opened = opened;
        info.certRejected = rejected;
        conn.reset();
        opened = false;
        active = false;
        if (events.onClosed) {
            events.onClosed(info);
        }
    }

    void StartAttempt() {
        if (nextCandidate >= candidates.size()) {
            Finish({});
            return;
        }
        const LobbyAddress a = candidates[nextCandidate++];
        opened = false;
        currentIsTls = a.scheme == "wss";
        const std::string host = a.host.find(':') != std::string::npos ? "[" + a.host + "]" : a.host;
        const std::string uri = a.scheme + "://" + host + ":" + std::to_string(a.port) + kLobbyPath;
        ap::net::WsOptions options;
        options.pin_sha256 = pin;
        if (pin.empty()) {
            options.trust_on_first = [](const std::string&) { return true; }; // first use: Fingerprint() is then pinned
        }
        try {
            conn = std::make_unique<ap::net::WsConn>(uri, options);
        } catch (const std::exception&) {
            conn.reset();
            Finish({});
        }
    }

    void Handle(const ap::net::WsEvent& event) {
        switch (event.kind) {
            case ap::net::WsEvent::Open:
                opened = true;
                if (currentIsTls && conn) {
                    lastFingerprint = conn->fingerprint();
                }
                if (events.onOpen) {
                    events.onOpen();
                }
                break;
            case ap::net::WsEvent::Text:
                if (opened && events.onText) {
                    events.onText(event.text);
                }
                break;
            case ap::net::WsEvent::Closed:
                Finish({});
                break;
            case ap::net::WsEvent::Error:
                if (currentIsTls && !opened && IsCertFailure(event.text)) {
                    Finish(pin.empty() ? "The server's certificate is not trusted."
                                       : "The server's certificate changed since it was first trusted.");
                } else if (currentIsTls && !opened && nextCandidate < candidates.size()) {
                    conn.reset();
                    StartAttempt(); // the TLS connection could not be made: try ws://
                } else {
                    Finish({});
                }
                break;
        }
    }
};

LobbyTransport::LobbyTransport(TransportEvents events) : mImpl(std::make_unique<Impl>(std::move(events))) {}

LobbyTransport::~LobbyTransport() = default;

void LobbyTransport::Connect(const std::string& address, const std::string& pinnedFingerprint) {
    Impl& m = *mImpl;
    m.conn.reset(); // late events of the old connection are dropped with it
    m.opened = false;
    m.active = true;
    m.pin = Lower(pinnedFingerprint);
    m.candidates.clear();
    m.nextCandidate = 0;
    const std::optional<LobbyAddress> parsed = ParseLobbyAddress(address);
    if (!parsed) {
        m.Finish({});
        return;
    }
    if (parsed->scheme.empty()) {
        m.candidates.push_back({ "wss", parsed->host, parsed->port });
        m.candidates.push_back({ "ws", parsed->host, parsed->port });
    } else {
        m.candidates.push_back(*parsed);
    }
    m.StartAttempt();
}

void LobbyTransport::Send(const std::string& text) {
    if (mImpl->conn && mImpl->opened) {
        mImpl->conn->send(text);
    }
}

void LobbyTransport::Close() {
    mImpl->conn.reset();
    mImpl->opened = false;
    mImpl->active = false;
}

void LobbyTransport::Poll() {
    Impl& m = *mImpl;
    ap::net::WsEvent event;
    while (m.active && m.conn && m.conn->poll(event)) {
        m.Handle(event);
    }
}

std::string LobbyTransport::Fingerprint() const {
    return mImpl->lastFingerprint;
}

} // namespace Archipelia::Lobby
