// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyDiscovery.cpp (our own code): the
// table logic is kept; asio and the io thread are replaced by a non-blocking Winsock socket drained on the caller's thread.
#include "lobby_discovery.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <map>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

namespace Archipelia::Lobby {

namespace {
using Clock = std::chrono::steady_clock;

struct Entry {
    DiscoveredServer server;
    Clock::time_point seen;     // the last beacon of this server, from any address
    Clock::time_point hostSeen; // the last beacon from the address `server.host` holds
    int order = 0;
};
} // namespace

struct LobbyDiscovery::Impl {
#ifdef _WIN32
    SOCKET socket = INVALID_SOCKET;
    bool wsa = false;
#endif
    std::array<char, kBeaconMaxBytes + 64> buffer{};
    std::map<std::string, Entry> table; // by the id of the server
    std::string error;
    bool running = false;
    bool continuous = false;
    Clock::time_point started;
    int counter = 0;

    ~Impl() { Close(); }

    void Close() {
#ifdef _WIN32
        if (socket != INVALID_SOCKET) {
            closesocket(socket);
            socket = INVALID_SOCKET;
        }
        if (wsa) {
            WSACleanup();
            wsa = false;
        }
#endif
    }

    bool Open() {
#ifdef _WIN32
        WSADATA data;
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
            return false;
        }
        wsa = true;
        socket = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (socket == INVALID_SOCKET) {
            return false;
        }
        const BOOL reuse = TRUE; // another client on this computer may listen too
        setsockopt(socket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof reuse);
        u_long nonBlocking = 1;
        ioctlsocket(socket, FIONBIO, &nonBlocking);
        sockaddr_in any{};
        any.sin_family = AF_INET;
        any.sin_addr.s_addr = htonl(INADDR_ANY);
        any.sin_port = htons(static_cast<u_short>(kBeaconPort));
        return bind(socket, reinterpret_cast<sockaddr*>(&any), sizeof any) == 0;
#else
        return false;
#endif
    }

    // Reads every datagram waiting, without blocking.
    void Drain() {
#ifdef _WIN32
        while (running && socket != INVALID_SOCKET) {
            sockaddr_in from{};
            int fromLength = sizeof from;
            const int got = recvfrom(socket, buffer.data(), static_cast<int>(buffer.size()), 0,
                                     reinterpret_cast<sockaddr*>(&from), &fromLength);
            if (got < 0) {
                return; // WSAEWOULDBLOCK: nothing more now
            }
            char text[INET_ADDRSTRLEN] = {};
            inet_ntop(AF_INET, &from.sin_addr, text, sizeof text);
            Take(std::string(buffer.data(), static_cast<size_t>(got)), text);
        }
#endif
    }

    void Take(const std::string& datagram, const std::string& host) {
        const std::optional<Beacon> beacon = ParseBeacon(datagram);
        if (!beacon) {
            return; // other traffic on the port
        }
        // One entry per server, whatever address its beacon came from (a server on several interfaces is heard once
        // per interface). The held address changes only for a better one or when the held one went quiet.
        const Clock::time_point now = Clock::now();
        Entry& entry = table[beacon->id];
        const bool fresh = entry.order == 0;
        if (fresh) {
            entry.order = ++counter;
        }
        const bool held = !fresh && entry.server.host == host;
        const bool better = !fresh && HostRank(host) > HostRank(entry.server.host);
        const bool heldQuiet = !fresh && now - entry.hostSeen > std::chrono::milliseconds(2 * kBeaconIntervalMs);
        entry.seen = now;
        entry.server.beacon = *beacon;
        entry.server.compatible = BeaconCompatible(*beacon);
        if (fresh || held || better || heldQuiet) {
            entry.server.host = host;
            entry.server.address = BeaconAddress(host, beacon->port);
            entry.hostSeen = now;
        }
    }
};

LobbyDiscovery::LobbyDiscovery() : mImpl(std::make_unique<Impl>()) {}
LobbyDiscovery::~LobbyDiscovery() = default;

LobbyDiscovery& LobbyDiscovery::Instance() {
    static LobbyDiscovery instance;
    return instance;
}

void LobbyDiscovery::Start(bool continuous) {
    Impl& d = *mImpl;
    if (Running()) {
        d.continuous = d.continuous || continuous;
        return;
    }
    d.Close(); // a finished scan still holds its socket
    d.table.clear();
    d.error.clear();
    d.counter = 0;
    d.continuous = continuous;
    if (!d.Open()) {
        d.Close();
        d.error = "Could not listen for servers on this network (UDP port " + std::to_string(kBeaconPort) +
                  "). Another program may be using it, or a firewall blocks it. Type the server address instead.";
        return;
    }
    d.running = true;
    d.started = Clock::now();
}

void LobbyDiscovery::Stop() {
    Impl& d = *mImpl;
    d.Drain();
    d.Close();
    d.running = false;
}

bool LobbyDiscovery::Running() {
    Impl& d = *mImpl;
    if (!d.running) {
        return false;
    }
    if (!d.continuous && Clock::now() - d.started >= std::chrono::milliseconds(kScanMs)) {
        Stop();
        return false;
    }
    return true;
}

bool LobbyDiscovery::Scanning() {
    Impl& d = *mImpl;
    return Running() && Clock::now() - d.started < std::chrono::milliseconds(kScanMs);
}

std::string LobbyDiscovery::Error() {
    return mImpl->error;
}

std::vector<DiscoveredServer> LobbyDiscovery::Servers() {
    Impl& d = *mImpl;
    Running();
    d.Drain();
    std::vector<const Entry*> entries;
    std::vector<DiscoveredServer> out;
    const Clock::time_point now = Clock::now();
    for (const auto& item : d.table) {
        const bool stale = d.running && now - item.second.seen > std::chrono::milliseconds(kBeaconExpiryMs);
        if (!stale) {
            entries.push_back(&item.second);
        }
    }
    std::sort(entries.begin(), entries.end(), [](const Entry* a, const Entry* b) { return a->order < b->order; });
    for (const Entry* entry : entries) {
        out.push_back(entry->server);
    }
    return out;
}

} // namespace Archipelia::Lobby
