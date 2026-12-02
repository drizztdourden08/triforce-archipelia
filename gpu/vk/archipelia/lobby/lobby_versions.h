#pragma once

// Archipelia: new file. Archipelago version rules of the client. The apworld's version is a minimum: the client joins a
// lobby whose engine (lobby.info.reply engine.ap) is at or above it, and at or below the manifest's maximumAp when that
// is declared (ours is not). The builds of the manifest are the versions we tested on; the client declares the lobby's
// own version and sends the newest build that is not newer than it. Pure.

#ifdef __cplusplus

#include <cstdio>
#include <map>
#include <string>

namespace Archipelia::Lobby {

// <0, 0, >0 like strcmp for two X.Y.Z strings (a part that is not a number counts as 0).
inline int CompareVersions(const std::string& a, const std::string& b) {
    int x[3] = { 0, 0, 0 };
    int y[3] = { 0, 0, 0 };
    std::sscanf(a.c_str(), "%d.%d.%d", &x[0], &x[1], &x[2]);
    std::sscanf(b.c_str(), "%d.%d.%d", &y[0], &y[1], &y[2]);
    for (int i = 0; i < 3; ++i) {
        if (x[i] != y[i]) {
            return x[i] < y[i] ? -1 : 1;
        }
    }
    return 0;
}

// The key of `builds` (build version -> anything) to use for a lobby engine at `engine`: the highest one <= engine, or
// builds.end() when every build is newer.
template <typename Builds>
typename Builds::const_iterator PickBuild(const Builds& builds, const std::string& engine) {
    auto best = builds.end();
    for (auto it = builds.begin(); it != builds.end(); ++it) {
        if (CompareVersions(it->first, engine) <= 0 && (best == builds.end() || CompareVersions(it->first, best->first) > 0)) {
            best = it;
        }
    }
    return best;
}

} // namespace Archipelia::Lobby

#endif // __cplusplus
