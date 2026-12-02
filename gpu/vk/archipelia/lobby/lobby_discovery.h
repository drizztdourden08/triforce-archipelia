#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyDiscovery.h (our own code).
// LAN discovery, the socket half (the record is in lobby_beacon.h). A scan listens on UDP port 38291 for the beacons
// of Archipelia servers (one every 5 s) for a little over two intervals, and keeps one entry per server (keyed by the
// server id, so one heard on two interfaces is listed once). The socket is non-blocking and has no thread: every
// accessor drains it on the caller's thread. Only the UDP broadcast beacon is listened to (no mDNS). A beacon is a
// hint; the lobby protocol still checks everything once the player joins. On a build without Winsock the scan reports
// an error and finds nothing.

#ifdef __cplusplus

#include <memory>
#include <string>
#include <vector>

#include "lobby_beacon.h"

namespace Archipelia::Lobby {

struct DiscoveredServer {
    Beacon beacon;
    std::string host;       // the sender address of the datagram
    std::string address;    // host:port, for the Server field
    bool compatible = true; // the server speaks a lobby protocol major this client speaks
};

class LobbyDiscovery {
  public:
    static LobbyDiscovery& Instance();

    // Starts a scan (the list is cleared). While one runs it only makes it continuous when asked to. Service thread.
    // continuous = the scan has no end of its own and Stop() ends it: the Lobby panel keeps it up while it is drawn.
    void Start(bool continuous = false);
    // Ends the scan; the list found so far stays.
    void Stop();
    // True while the scan listens. A scan that is not continuous ends by itself after kScanMs.
    bool Running();
    // True while the scan's first kScanMs run: a continuous scan keeps listening after that, but the sweep is over.
    bool Scanning();
    // Why the scan could not listen (the port is busy, no network), else empty.
    std::string Error();
    // The servers found, in the order they were first heard. While scanning, one not heard for kBeaconExpiryMs is left out.
    std::vector<DiscoveredServer> Servers();

    static constexpr int kScanMs = 11000;

  private:
    LobbyDiscovery();
    ~LobbyDiscovery();
    struct Impl;
    std::unique_ptr<Impl> mImpl;
};

} // namespace Archipelia::Lobby

#endif // __cplusplus
