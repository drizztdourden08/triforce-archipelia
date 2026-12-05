// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbySeat.cpp (our own code): same
// behaviour, a JSON file in place of CVars.
#include "lobby_seat.h"

#include <cstdio>
#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

namespace Archipelia::Lobby::Seat {

namespace {

std::string sFile;
std::string sSavedToken; // what the file holds now, to write only on a change
std::string sSavedMemberId;
std::string sSavedName;

std::string Text(const nlohmann::json& j, const char* key) {
    const auto it = j.find(key);
    return it != j.end() && it->is_string() ? it->get<std::string>() : std::string();
}

SavedSeat Load() {
    SavedSeat seat;
    if (sFile.empty()) {
        return seat;
    }
    std::ifstream in(sFile, std::ios::binary);
    if (!in) {
        return seat;
    }
    std::stringstream buffer;
    buffer << in.rdbuf();
    const nlohmann::json j = nlohmann::json::parse(buffer.str(), nullptr, false);
    if (!j.is_object()) {
        return seat;
    }
    return { Text(j, "token"), Text(j, "memberId"), Text(j, "address"), Text(j, "code"), Text(j, "joinToken"), Text(j, "name") };
}

void Store(const SavedSeat& seat) {
    if (sFile.empty()) {
        return;
    }
    nlohmann::json j = { { "token", seat.token }, { "memberId", seat.memberId }, { "address", seat.address }, { "code", seat.code },
                         { "joinToken", seat.joinToken }, { "name", seat.name } };
    std::ofstream out(sFile, std::ios::binary | std::ios::trunc);
    if (out) {
        out << j.dump(2);
    }
}

} // namespace

void SetFile(const std::string& path) {
    sFile = path;
}

SavedSeat Current() {
    return Load();
}

SavedSeat Matching(const std::string& address, const std::string& normalizedCode) {
    SavedSeat seat = Load();
    if (seat.token.empty() || seat.address != address || seat.code != normalizedCode) {
        return SavedSeat();
    }
    return seat;
}

void Remember(const std::string& token, const std::string& memberId) {
    sSavedToken = token;
    sSavedMemberId = memberId;
}

void Save(const std::string& token, const std::string& memberId, const std::string& address,
          const std::string& normalizedCode, const std::string& joinToken, const std::string& name) {
    if (token == sSavedToken && memberId == sSavedMemberId && name == sSavedName) {
        return;
    }
    Store({ token, memberId, address, normalizedCode, joinToken, name });
    Remember(token, memberId);
    sSavedName = name;
}

bool Forget() {
    const bool had = !sFile.empty() && (!Load().token.empty() || !sSavedToken.empty());
    if (had) {
        std::remove(sFile.c_str());
    }
    Remember(std::string(), std::string());
    sSavedName.clear();
    return had;
}

} // namespace Archipelia::Lobby::Seat
