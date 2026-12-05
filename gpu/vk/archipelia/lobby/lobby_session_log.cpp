// Archipelia: the log lines of the hello and the server's answer, so a refusal (unlisted-not-allowed, ...) can be read
// in the game's log without a packet capture. The member token is never logged.
#include <string>

#include "../ap_log.h"
#include "lobby_session_internal.h"

namespace Archipelia::Lobby::Detail {

void LogHello(const HelloData& plan) {
    std::string line = "lobby hello: client id " + plan.client.id;
    for (const WorldEntry& w : plan.worlds) {
        line += "; world " + w.game + " module " + w.module + " version " + w.worldVersion + " sha256 " +
                w.sha256.substr(0, 12) + (w.proofBundle.is_null() ? " proof: none (unlisted)" : " proof: bundle present");
    }
    ap::log(line);
}

void LogWelcome(const Welcome& m) {
    ap::log("lobby welcome: memberId " + m.memberId + (m.resumed ? " (resumed)" : "") + ", admission " + ToString(m.admission));
}

void LogError(const ErrorMsg& m) {
    ap::log(std::string("lobby ") + (m.fatal ? "refusal" : "error") + ": " + m.code + ": " + m.message);
}

} // namespace Archipelia::Lobby::Detail
