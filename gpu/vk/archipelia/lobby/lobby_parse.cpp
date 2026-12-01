#include "lobby_parse_read.h"

#include <algorithm>

// Archipelia: ported from X:/archipelia-soh soh/soh/Network/Archipelia/Lobby/LobbyParse.cpp (our own code).
// Server frames: text -> typed message. The probe frames (browse reply) are in lobby_parse_probe.cpp.

namespace Archipelia::Lobby {

namespace Parsing {

OpenSeats ReadOpenSeats(const json& o, const std::string& where) {
    return OpenSeats{ static_cast<int>(Int(o, "total", where)), static_cast<int>(Int(o, "free", where)) };
}

InfoReply ReadInfoReply(const json& j) {
    const json& lobby = Req(j, "lobby", "");
    InfoReply m;
    m.lobbyName = Str(lobby, "name", "lobby");
    m.engineAp = Str(Req(lobby, "engine", "lobby"), "ap", "lobby.engine");
    m.phase = PhaseField(lobby, "phase", "lobby");
    m.joinable = Bool(lobby, "joinable", "lobby");
    m.admission = Str(lobby, "admission", "lobby");
    m.allowUnlisted = Bool(lobby, "allowUnlisted", "lobby");
    if (lobby.contains("seats") && lobby.at("seats").is_array()) {
        for (const json& seat : lobby.at("seats")) {
            m.seats.push_back({ Str(seat, "name", "lobby.seats"), Bool(seat, "free", "lobby.seats") });
        }
    }
    if (lobby.contains("open") && lobby.at("open").is_object()) {
        m.open = ReadOpenSeats(lobby.at("open"), "lobby.open");
    }
    m.limits = ReadLimits(j);
    return m;
}

Welcome ReadWelcome(const json& j) {
    const json& lobby = Req(j, "lobby", "");
    const json& member = Req(j, "member", "");
    Welcome m;
    m.lobbyId = Str(lobby, "id", "lobby");
    m.lobbyName = Str(lobby, "name", "lobby");
    m.engineAp = Str(Req(lobby, "engine", "lobby"), "ap", "lobby.engine");
    m.phase = PhaseField(lobby, "phase", "lobby");
    m.memberId = Str(member, "id", "member");
    m.token = Str(member, "token", "member");
    m.admission = EnumOf(Str(member, "admission", "member"), kAdmissions, "member.admission");
    m.trust = EnumOf(Str(member, "trust", "member"), kTrusts, "member.trust");
    m.resumed = member.contains("resumed") && member.at("resumed") == true;
    m.need = StrList(j, "need", "");
    m.limits = ReadLimits(j);
    return m;
}

ErrorMsg ReadError(const json& j) {
    ErrorMsg m;
    m.code = Str(j, "code", "");
    m.message = Str(j, "message", "");
    m.fatal = Bool(j, "fatal", "");
    if (j.contains("re") && j.at("re").is_number_integer()) {
        m.re = j.at("re").get<int>();
    }
    m.field = OptStr(j, "field");
    m.slot = OptStr(j, "slot");
    m.lobbyAp = OptStr(j, "lobbyAp");
    if (j.contains("retryAfter") && j.at("retryAfter").is_number()) {
        m.retryAfter = static_cast<int>(j.at("retryAfter").get<double>());
    }
    return m;
}

AdmissionMsg ReadAdmission(const json& j) {
    AdmissionMsg m;
    m.state = EnumOf(Str(j, "state", ""), kAdmissions, "state");
    m.reason = OptStr(j, "reason");
    return m;
}

LobbyStateMsg ReadLobbyState(const json& j) {
    LobbyStateMsg m;
    m.rev = Int(j, "rev", "");
    m.phase = PhaseField(j, "phase", "");
    for (const json& member : Req(j, "members", "")) {
        StateMember out;
        out.id = Str(member, "id", "members");
        const std::string admission = OptStr(member, "admission");
        out.admission = admission.empty() ? Admission::Pending : EnumOf(admission, kAdmissions, "members.admission");
        out.ready = member.contains("ready") && member.at("ready") == true;
        if (member.contains("slots") && member.at("slots").is_array()) {
            for (const json& slot : member.at("slots")) {
                StateSlot s;
                s.name = Str(slot, "name", "members.slots");
                s.game = OptStr(slot, "game");
                const std::string state = OptStr(slot, "state");
                s.status = state.empty() ? SlotStatus::Uploading : EnumOf(state, kSlotStates, "members.slots.state");
                s.reason = OptStr(slot, "reason");
                out.slots.push_back(std::move(s));
            }
        }
        m.members.push_back(std::move(out));
    }
    if (j.contains("others") && j.at("others").is_object()) {
        const json& others = j.at("others");
        m.othersApproved = static_cast<int>(Int(others, "approved", "others"));
        m.othersPending = static_cast<int>(Int(others, "pending", "others"));
    }
    return m;
}

ProgressMsg ReadProgress(const json& j) {
    ProgressMsg m;
    m.phase = PhaseField(j, "phase", "");
    m.step = Str(j, "step", "");
    const json& fraction = Req(j, "fraction", "");
    if (!fraction.is_number()) {
        throw BadField("fraction");
    }
    m.fraction = std::clamp(fraction.get<double>(), 0.0, 1.0);
    return m;
}

StartedMsg ReadStarted(const json& j) {
    const json& room = Req(j, "room", "");
    StartedMsg m;
    m.seed = Str(j, "seed", "");
    m.engineAp = Str(Req(j, "engine", ""), "ap", "engine");
    m.address = Str(room, "address", "room");
    m.host = Str(room, "host", "room");
    m.port = static_cast<int>(Int(room, "port", "room"));
    m.tls = EnumOf(Str(room, "tls", "room"), kTlsModes, "room.tls");
    m.password = OptStr(room, "password");
    m.localAddress = OptStr(room, "localAddress");
    m.roomUrl = OptStr(room, "roomUrl");
    for (const json& slot : Req(j, "slots", "")) {
        StartedSlot s;
        s.name = Str(slot, "name", "slots");
        s.game = OptStr(slot, "game");
        s.team = slot.contains("team") && slot.at("team").is_number_integer() ? slot.at("team").get<int>() : 0;
        if (slot.contains("files") && slot.at("files").is_array()) {
            for (const json& f : slot.at("files")) {
                s.files.push_back({ Str(f, "fileId", "files"), Str(f, "name", "files"), Int(f, "size", "files"),
                                    Str(f, "sha256", "files") });
            }
        }
        m.slots.push_back(std::move(s));
    }
    return m;
}

RoomStatusMsg ReadRoomStatus(const json& j) {
    const std::string state = Str(j, "state", "");
    if (state != "hosting" && state != "stopped") {
        throw BadField("state");
    }
    return RoomStatusMsg{ state == "hosting", OptStr(j, "address") };
}

} // namespace Parsing

namespace {

using namespace Parsing;

ParseOutcome Parse(const json& frame) {
    ParseOutcome out;
    if (!frame.is_object() || !frame.contains("type") || !frame.at("type").is_string()) {
        out.kind = ParseOutcome::Kind::Invalid;
        out.problem = "type";
        return out;
    }
    const std::string type = frame.at("type").get<std::string>();
    try {
        out.kind = ParseOutcome::Kind::Message;
        if (type == "lobby.info.reply") {
            out.message = ReadInfoReply(frame);
        } else if (type == "welcome") {
            out.message = ReadWelcome(frame);
        } else if (type == "error") {
            out.message = ReadError(frame);
        } else if (type == "admission") {
            out.message = ReadAdmission(frame);
        } else if (type == "lobby.state") {
            out.message = ReadLobbyState(frame);
        } else if (type == "lobby.progress") {
            out.message = ReadProgress(frame);
        } else if (type == "lobby.started") {
            out.message = ReadStarted(frame);
        } else if (type == "lobby.failed") {
            out.message = FailedMsg{ Str(frame, "stage", ""), Str(frame, "message", "") };
        } else if (type == "room.status") {
            out.message = ReadRoomStatus(frame);
        } else if (type == "slots.ok") {
            out.message = SlotsOkMsg{ StrList(frame, "need", "") };
        } else if (type == "upload.ready") {
            out.message = UploadReadyMsg{ Str(frame, "sha256", ""), Int(frame, "offset", "") };
        } else if (type == "upload.done") {
            out.message = UploadDoneMsg{ Str(frame, "sha256", ""), Bool(frame, "ok", "") };
        } else {
            out.kind = ParseOutcome::Kind::Ignored; // unknown type, lobby.browse.reply, file.chunk, file.done
        }
    } catch (const BadField& e) {
        out.kind = ParseOutcome::Kind::Invalid;
        out.problem = e.what();
    }
    return out;
}

} // namespace

const char* ToString(ServerPhase value) {
    for (const auto& [name, phase] : Parsing::kPhases) {
        if (phase == value) {
            return name;
        }
    }
    return "open";
}

const char* ToString(Admission value) {
    for (const auto& [name, admission] : Parsing::kAdmissions) {
        if (admission == value) {
            return name;
        }
    }
    return "pending";
}

ParseOutcome ParseServerMessage(const json& frame) {
    return Parse(frame);
}

ParseOutcome ParseServerMessage(const std::string& text) {
    json frame = json::parse(text, nullptr, false);
    if (frame.is_discarded() || !frame.is_object()) {
        ParseOutcome out;
        out.kind = ParseOutcome::Kind::Invalid;
        out.problem = "frame";
        return out;
    }
    return Parse(frame);
}

} // namespace Archipelia::Lobby
