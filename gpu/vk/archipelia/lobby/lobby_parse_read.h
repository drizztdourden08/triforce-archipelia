#pragma once

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyParse.cpp (our own code).
// Reading helpers of the server frame parser, shared by lobby_parse.cpp and lobby_parse_probe.cpp. Every reader
// throws BadField(path) so the parser can say which field is wrong.

#ifdef __cplusplus

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "lobby_messages.h"
#include "lobby_server_messages.h"

namespace Archipelia::Lobby::Parsing {

using json = nlohmann::json;

struct BadField : std::runtime_error {
    using std::runtime_error::runtime_error;
};

inline std::string Join(const std::string& where, const char* key) {
    return where.empty() ? std::string(key) : where + "." + key;
}

inline const json& Req(const json& o, const char* key, const std::string& where) {
    if (!o.is_object() || !o.contains(key)) {
        throw BadField(Join(where, key));
    }
    return o.at(key);
}

inline std::string Str(const json& o, const char* key, const std::string& where) {
    const json& v = Req(o, key, where);
    if (!v.is_string()) {
        throw BadField(Join(where, key));
    }
    return v.get<std::string>();
}

inline int64_t Int(const json& o, const char* key, const std::string& where) {
    const json& v = Req(o, key, where);
    if (!v.is_number_integer()) {
        throw BadField(Join(where, key));
    }
    return v.get<int64_t>();
}

inline bool Bool(const json& o, const char* key, const std::string& where) {
    const json& v = Req(o, key, where);
    if (!v.is_boolean()) {
        throw BadField(Join(where, key));
    }
    return v.get<bool>();
}

inline std::string OptStr(const json& o, const char* key) {
    return o.is_object() && o.contains(key) && o.at(key).is_string() ? o.at(key).get<std::string>() : std::string();
}

inline std::vector<std::string> StrList(const json& o, const char* key, const std::string& where) {
    const json& v = Req(o, key, where);
    if (!v.is_array()) {
        throw BadField(Join(where, key));
    }
    std::vector<std::string> out;
    for (const json& item : v) {
        if (!item.is_string()) {
            throw BadField(Join(where, key));
        }
        out.push_back(item.get<std::string>());
    }
    return out;
}

template <typename E, size_t N> E EnumOf(const std::string& text, const std::pair<const char*, E> (&table)[N],
                                         const std::string& path) {
    for (const auto& [name, value] : table) {
        if (text == name) {
            return value;
        }
    }
    throw BadField(path);
}

inline const std::pair<const char*, ServerPhase> kPhases[] = {
    { "open", ServerPhase::Open },       { "locked", ServerPhase::Locked },   { "generating", ServerPhase::Generating },
    { "hosting", ServerPhase::Hosting }, { "closed", ServerPhase::Closed },   { "failed", ServerPhase::Failed },
};
inline const std::pair<const char*, Admission> kAdmissions[] = {
    { "pending", Admission::Pending }, { "approved", Admission::Approved },
    { "refused", Admission::Refused }, { "removed", Admission::Removed },
};
inline const std::pair<const char*, Trust> kTrusts[] = { { "verified", Trust::Verified }, { "unlisted", Trust::Unlisted } };
inline const std::pair<const char*, SlotStatus> kSlotStates[] = {
    { "uploading", SlotStatus::Uploading }, { "checking", SlotStatus::Checking },
    { "waiting-consent", SlotStatus::WaitingConsent }, { "ok", SlotStatus::Ok }, { "refused", SlotStatus::Refused },
};
inline const std::pair<const char*, RoomTls> kTlsModes[] = {
    { "yes", RoomTls::Yes }, { "no", RoomTls::No }, { "auto", RoomTls::Auto },
};

inline ServerPhase PhaseField(const json& o, const char* key, const std::string& where) {
    return EnumOf(Str(o, key, where), kPhases, Join(where, key));
}

inline Limits ReadLimits(const json& o) {
    const json& l = Req(o, "limits", "");
    Limits out;
    out.maxMessageBytes = Int(l, "maxMessageBytes", "limits");
    out.chunkBytes = Int(l, "chunkBytes", "limits");
    out.maxWorldBytes = Int(l, "maxWorldBytes", "limits");
    out.maxYamlBytes = Int(l, "maxYamlBytes", "limits");
    out.maxMemberBytes = Int(l, "maxMemberBytes", "limits");
    if (out.chunkBytes <= 0 || out.maxMessageBytes <= 0) {
        throw BadField("limits");
    }
    return out;
}

// ---------------------------------------------------------------------------------------------------------------------
// One reader per server message type
// ---------------------------------------------------------------------------------------------------------------------

OpenSeats ReadOpenSeats(const json& o, const std::string& where);
InfoReply ReadInfoReply(const json& j);
ErrorMsg ReadError(const json& j);
BrowseReply ReadBrowseReply(const json& j);

} // namespace Archipelia::Lobby::Parsing

#endif // __cplusplus
