// Archipelia lobby port (gpu/vk/archipelia/lobby, options): the pure parts, against the lobby-protocol fixtures.
// Written for this repository; not run by the author of the port (no build was allowed). Driver: tests/test_archipelia_lobby.py.
//
//   lobby_test <fixtures-dir>     the fixtures dir is ARCHIPELIA_PROTOCOL_DIR/fixtures (X:/archipelia/packages/lobby-protocol)
//
// 1. every server frame of every fixture parses (placeholders of the fixture format replaced by plausible values);
// 2. lobby.started of file-download.jsonl lists the file, and FileFetch takes the fixture's chunks to the 5 bytes;
// 3. FileFetch refuses a wrong sha, a wrong size, a gap, and takes chunks out of order;
// 4. addresses, lobby codes, the file.get frame; the OOTRR player YAML.
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "../../gpu/vk/archipelia/lobby/lobby_address.h"
#include "../../gpu/vk/archipelia/lobby/lobby_files.h"
#include "../../gpu/vk/archipelia/lobby/lobby_messages.h"
#include "../../gpu/vk/archipelia/lobby/lobby_rows.h"
#include "../../gpu/vk/archipelia/lobby/lobby_seat.h"
#include "../../gpu/vk/archipelia/lobby/lobby_server_messages.h"
#include "../../gpu/vk/archipelia/lobby/lobby_sources.h"
#include "../../gpu/vk/archipelia/lobby/lobby_session.h"
#include "../../gpu/vk/archipelia/lobby/lobby_versions.h"
#include "../../gpu/vk/archipelia/lobby/lobby_zip.h"
#include "../../gpu/vk/archipelia/net/base64.h"
#include "../../gpu/vk/archipelia/net/sha256.h"
#include "../../gpu/vk/archipelia/options/opt_ootrr.h"

namespace L = Archipelia::Lobby;
using json = nlohmann::json;

static int gFails = 0;

static void Check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL: %s\n", what.c_str());
        gFails++;
    }
}

// The fixture placeholders -> values the parser accepts. {"$has": X} inside a list stands for an item like X.
static json Fill(const json& in) {
    if (in.is_string()) {
        const std::string s = in.get<std::string>();
        if (s == "$any_int") return 1;
        if (s == "$any_num") return 0.5;
        if (s == "$any_tls") return "auto";
        if (s == "$any_str") return "x";
        if (s == "$token") return std::string(43, 'T');
        if (s == "$member") return "m_1";
        return in;
    }
    if (in.is_array()) {
        json out = json::array();
        for (const json& item : in) {
            out.push_back(Fill(item.is_object() && item.contains("$has") ? item.at("$has") : item));
        }
        return out;
    }
    if (in.is_object()) {
        json out = json::object();
        for (auto it = in.begin(); it != in.end(); ++it) {
            out[it.key()] = Fill(it.value());
        }
        return out;
    }
    return in;
}

static std::vector<json> Lines(const std::filesystem::path& file) {
    std::vector<json> out;
    std::ifstream in(file);
    std::string line;
    while (std::getline(in, line)) {
        const json j = json::parse(line, nullptr, false);
        if (j.is_object()) {
            out.push_back(j);
        }
    }
    return out;
}

static void ParseAllFixtures(const std::filesystem::path& dir) {
    int frames = 0;
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
        if (entry.path().extension() != ".jsonl") continue;
        for (const json& line : Lines(entry.path())) {
            if (line.value("dir", "") != "s2c" || !line.contains("msg") || !line.at("msg").is_object()) continue;
            const json frame = Fill(line.at("msg"));
            const L::ParseOutcome out = L::ParseServerMessage(frame);
            frames++;
            Check(out.kind != L::ParseOutcome::Kind::Invalid,
                  entry.path().filename().string() + ": " + frame.value("type", "?") + " is not read (" + out.problem + ")");
        }
    }
    Check(frames > 100, "the fixtures gave only " + std::to_string(frames) + " server frames");
}

static const std::string kPatch = "patch";
static const std::string kPatchSha = "a4895eb44afc336fecbba6e520cd67e178dace0276655d102fceffa8e5f70570";

static json Chunk(int seq, int offset, const std::string& bytes) {
    return { { "type", "file.chunk" }, { "re", seq }, { "fileId", "f_1" }, { "offset", offset }, { "data", ap::base64_encode(bytes) } };
}

static json Done(int seq, const std::string& sha) {
    return { { "type", "file.done" }, { "re", seq }, { "fileId", "f_1" }, { "sha256", sha } };
}

static L::StartedFile Announced(int64_t size, const std::string& sha) {
    return { "f_1", "Link.apootrr", size, sha };
}

static void FileDownloadFixture(const std::filesystem::path& dir) {
    std::vector<json> lines = Lines(dir / "file-download.jsonl");
    L::StartedFile file;
    bool found = false;
    for (const json& line : lines) {
        if (line.value("dir", "") == "s2c" && line.at("msg").value("type", "") == "lobby.started") {
            const L::ParseOutcome out = L::ParseServerMessage(Fill(line.at("msg")));
            Check(out.kind == L::ParseOutcome::Kind::Message, "lobby.started of file-download is not read");
            if (out.kind == L::ParseOutcome::Kind::Message) {
                const auto& started = std::get<L::StartedMsg>(out.message);
                Check(started.slots.size() == 1 && started.slots[0].files.size() == 1, "lobby.started lists no file");
                if (started.slots.size() == 1 && started.slots[0].files.size() == 1) {
                    file = started.slots[0].files[0];
                    found = true;
                }
            }
        }
    }
    Check(found, "no file in lobby.started");
    if (!found) return;
    Check(file.name == "Link.aprotp" && file.size == 5 && file.sha256 == kPatchSha, "the announced file is not as the fixture says");
    L::FileFetch fetch(file, 2);
    const json request = fetch.Request();
    Check(request.value("type", "") == "file.get" && request.value("seq", 0) == 2 && request.value("fileId", "") == "f_1",
          "file.get frame");
    for (const json& line : lines) {
        if (line.value("dir", "") == "s2c") {
            const std::string type = line.at("msg").value("type", "");
            if (type == "file.chunk" || type == "file.done") fetch.Feed(line.at("msg").dump());
        }
    }
    Check(fetch.state() == L::FileFetch::State::Done && fetch.bytes() == kPatch, "the fixture's chunks do not give the file: " + fetch.error());
}

static void FetchRules() {
    {   // chunks out of order
        L::FileFetch f(Announced(5, kPatchSha), 7);
        f.Feed(Chunk(7, 3, "ch").dump());
        f.Feed(Chunk(7, 0, "pat").dump());
        f.Feed(Done(7, kPatchSha).dump());
        Check(f.state() == L::FileFetch::State::Done && f.bytes() == kPatch, "out-of-order chunks");
    }
    {   // another request's frames are not ours
        L::FileFetch f(Announced(5, kPatchSha), 7);
        f.Feed(Chunk(8, 0, "XXXXX").dump());
        f.Feed(Chunk(7, 0, kPatch).dump());
        f.Feed(Done(7, kPatchSha).dump());
        Check(f.state() == L::FileFetch::State::Done, "a frame of another request was taken");
    }
    {   // wrong bytes: sha mismatch
        L::FileFetch f(Announced(5, kPatchSha), 7);
        f.Feed(Chunk(7, 0, "patcX").dump());
        f.Feed(Done(7, kPatchSha).dump());
        Check(f.state() == L::FileFetch::State::Failed && f.bytes().empty(), "a wrong sha was accepted");
    }
    {   // short: size mismatch
        L::FileFetch f(Announced(5, kPatchSha), 7);
        f.Feed(Chunk(7, 0, "pat").dump());
        f.Feed(Done(7, kPatchSha).dump());
        Check(f.state() == L::FileFetch::State::Failed, "a short file was accepted");
    }
    {   // gap
        L::FileFetch f(Announced(5, kPatchSha), 7);
        f.Feed(Chunk(7, 0, "pa").dump());
        f.Feed(Chunk(7, 3, "ch").dump());
        f.Feed(Done(7, kPatchSha).dump());
        Check(f.state() == L::FileFetch::State::Failed, "a gap was accepted");
    }
    {   // more than announced
        L::FileFetch f(Announced(5, kPatchSha), 7);
        f.Feed(Chunk(7, 0, "patch!").dump());
        Check(f.state() == L::FileFetch::State::Failed, "extra bytes were accepted");
    }
    {   // an error answering our request
        L::FileFetch f(Announced(5, kPatchSha), 7);
        f.Feed(json({ { "type", "error" }, { "re", 7 }, { "code", "not-found" }, { "message", "gone" } }).dump());
        Check(f.state() == L::FileFetch::State::Failed, "an error frame did not fail the fetch");
    }
}

static void SmallThings() {
    const auto a = L::ParseLobbyAddress("example.org");
    Check(a && a->host == "example.org" && a->port == 38290 && a->scheme.empty(), "bare address");
    const auto b = L::ParseLobbyAddress("wss://[::1]:4000/x");
    Check(b && b->host == "::1" && b->port == 4000 && b->scheme == "wss", "wss v6 address");
    Check(!L::ParseLobbyAddress("host:99999"), "port out of range");
    Check(L::IsLoopbackHost("127.0.0.1") && L::IsLoopbackHost("localhost") && !L::IsLoopbackHost("example.org"), "loopback");
    const auto code = L::NormalizeLobbyCode("k7qm4xt2");
    Check(code && *code == "K7QM-4XT2", "lobby code");
    Check(!L::NormalizeLobbyCode("nope"), "bad lobby code");
    Check(ap::sha256_hex(kPatch) == kPatchSha, "sha256 of 'patch'");

    std::string error;
    const std::string yaml = Archipelia::BuildOotrrPlayerYaml("Link", "OOTRR", "default", "S1:AbCd", error);
    Check(!yaml.empty(), "ootrr yaml: " + error);
    Check(yaml.find("name: Link") != std::string::npos && yaml.find("game: OOTRR") != std::string::npos &&
              yaml.find("preset: default") != std::string::npos && yaml.find("settings_string") != std::string::npos &&
              yaml.find("ootrr_plando") != std::string::npos,
          "ootrr yaml content:\n" + yaml);
    const std::string bad = Archipelia::BuildOotrrPlayerYaml("", "OOTRR", "", "", error);
    Check(bad.empty() && !error.empty(), "an empty slot name was accepted");
}

static std::string ReadAll(const std::filesystem::path& file) {
    std::ifstream in(file, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// Zips written by the Python test: a stored entry, a deflated one, and a few KB of varied text (dynamic Huffman).
static void ZipManifests(const std::filesystem::path& dir) {
    for (const char* name : {"stored", "deflated", "dynamic"}) {
        const std::string bytes = ReadAll(dir / (std::string(name) + ".apworld"));
        L::WorldManifest m;
        std::string error;
        const bool ok = L::ReadWorldManifest(bytes, &m, &error);
        Check(ok, std::string(name) + " apworld: " + error);
        Check(ok && m.game == "OOTRR" && m.worldVersion == "1.2.3" && m.module == "ootrr", std::string(name) + " manifest fields");
    }
    const std::string deflated = ReadAll(dir / "deflated.apworld");
    L::WorldManifest m;
    std::string error;
    Check(!L::ReadWorldManifest(deflated.substr(0, deflated.size() / 2), &m, &error) && !error.empty(), "a cut zip was accepted");
    std::string damaged = deflated;
    // the central directory (last copy of the name) is what the reader lists: its entry is no longer <package>/archipelago.json
    damaged[damaged.rfind("archipelago.json") - 1] = 'x';
    Check(!L::ReadWorldManifest(damaged, &m, &error), "a zip without the manifest was accepted");
}

// A plan with builds tested on 0.6.7 and 0.6.8 (different client ids tell them apart) and the world's minimum 0.6.7.
static std::shared_ptr<const L::HelloData> TestedPlan(const std::string& maximumAp) {
    auto plan = std::make_shared<L::HelloData>();
    plan->lobbyCode = "K7QM-4XT2";
    plan->displayName = "Link";
    plan->capabilities = { "slots.yaml", "worlds.upload" };
    plan->slots.push_back({ "Link", "OOTRR", std::string(64, 'b'), 10 });
    L::WorldEntry world;
    world.game = "OOTRR";
    world.module = "ootrr";
    world.worldVersion = "0.4.0";
    world.sha256 = std::string(64, 'a');
    world.size = 100;
    L::ClientInfo client = { "triforce-archipelia", "Triforce Archipelia", "0.9.0", "", "windows", "x64", "" };
    L::ClientInfo old = client;
    old.id = "triforce-archipelia-unsigned";
    plan->builds["0.6.7"] = { old, { world } };
    plan->builds["0.6.8"] = { client, { world } };
    plan->minimumAp = "0.6.7";
    plan->maximumAp = maximumAp;
    plan->archipelagoVersion = "0.6.8";
    plan->client = client;
    plan->worlds = { world };
    return plan;
}

// What the client does when lobby.info.reply says the engine is `engineAp`: the version and client id of its hello,
// or empty strings and the failure text.
static void Reply(const std::string& engineAp, const std::string& maximumAp, std::string* version, std::string* client,
                  std::string* problem) {
    L::Step step = L::OnConnected(L::NewSession(TestedPlan(maximumAp), true));
    L::InfoReply reply;
    reply.engineAp = engineAp;
    step = L::Reduce(step.state, L::ServerMessage(reply));
    version->clear();
    client->clear();
    problem->clear();
    for (const L::Effect& e : step.effects) {
        if (e.kind == L::Effect::Kind::Send && e.frame.value("type", "") == "hello") {
            *version = e.frame.at("archipelago").at("version").get<std::string>();
            *client = e.frame.at("client").at("id").get<std::string>();
        }
    }
    if (step.state.failure) {
        *problem = step.state.failure->message;
    }
}

// The world's version is a minimum: any engine at or above it is declared as itself, with the newest build not newer
// than it; below the minimum (or above a declared maximum) the join fails and the message names the limit.
static void VersionRange() {
    std::string version, client, problem;
    Reply("0.6.7", "", &version, &client, &problem);
    Check(version == "0.6.7" && client == "triforce-archipelia-unsigned", "0.6.7 lobby: declares 0.6.7, the 0.6.7 build");
    Reply("0.6.8", "", &version, &client, &problem);
    Check(version == "0.6.8" && client == "triforce-archipelia", "0.6.8 lobby: declares 0.6.8, the 0.6.8 build");
    Reply("0.6.9", "", &version, &client, &problem);
    Check(version == "0.6.9" && client == "triforce-archipelia", "0.6.9 lobby: declares 0.6.9 with the 0.6.8 build (got " + version + " " + client + ")");
    Reply("0.7.0", "", &version, &client, &problem);
    Check(version == "0.7.0" && client == "triforce-archipelia", "0.7.0 lobby: declares 0.7.0 with the 0.6.8 build");
    Reply("0.6.6", "", &version, &client, &problem);
    Check(version.empty() && problem.find("0.6.7 or newer") != std::string::npos,
          "0.6.6 lobby: refused, the message names the minimum 0.6.7 (got: " + problem + ")");
    Reply("0.7.0", "0.6.9", &version, &client, &problem);
    Check(version.empty() && problem.find("0.6.9 or older") != std::string::npos,
          "a manifest maximum 0.6.9: a 0.7.0 lobby is refused (got: " + problem + ")");
    Check(L::CompareVersions("0.6.10", "0.6.9") > 0 && L::CompareVersions("1.0.0", "0.9.9") > 0, "versions compare by number");
}

static L::DiscoveredServer Heard(const std::string& address, bool compatible) {
    L::DiscoveredServer s;
    s.address = address;
    s.compatible = compatible;
    return s;
}

static void SourcePlans() {
    const std::vector<L::DiscoveredServer> heard = {Heard("10.0.0.2:38290", true), Heard("10.0.0.3:38290", false),
                                                    Heard("10.0.0.4:38290", true)};
    L::SourcePlan p = L::PlanSources(L::Where::Local, L::Detect::Auto, 38290, heard);
    Check(p.servers == std::vector<std::string>{"localhost:38290"} && !p.scan, "Local+Auto: localhost, no scan");
    p = L::PlanSources(L::Where::Local, L::Detect::Auto, 0, heard);
    Check(p.servers.size() == 1 && p.servers[0] == "localhost:38290", "local port 0 falls back to 38290");
    p = L::PlanSources(L::Where::Local, L::Detect::Auto, 70000, heard);
    Check(p.servers.size() == 1 && p.servers[0] == "localhost:38290", "local port out of range falls back to 38290");
    p = L::PlanSources(L::Where::Local, L::Detect::Auto, 4000, heard);
    Check(p.servers.size() == 1 && p.servers[0] == "localhost:4000", "local port is used");
    p = L::PlanSources(L::Where::Lan, L::Detect::Auto, 38290, heard);
    Check(p.scan && p.servers == std::vector<std::string>{"10.0.0.2:38290", "10.0.0.4:38290"},
          "Lan+Auto: compatible servers in the order heard, scan");
    p = L::PlanSources(L::Where::Lan, L::Detect::Manual, 38290, heard);
    Check(p.servers.empty() && !p.scan, "Lan+Manual: nothing");
    p = L::PlanSources(L::Where::Local, L::Detect::Manual, 38290, heard);
    Check(p.servers.empty() && !p.scan, "Local+Manual: nothing");
    p = L::PlanSources(L::Where::Remote, L::Detect::Auto, 38290, heard);
    Check(p.servers.empty() && !p.scan, "Remote+Auto behaves as Manual");
    Check(L::EffectiveDetect(L::Where::Remote, L::Detect::Auto) == L::Detect::Manual &&
              L::EffectiveDetect(L::Where::Lan, L::Detect::Auto) == L::Detect::Auto,
          "EffectiveDetect: Remote is Manual");
    Check(L::ManualAddress(L::Where::Local, "") == "localhost", "Manual Local empty host is localhost");
    Check(L::ManualAddress(L::Where::Local, ":38291") == "localhost:38291", "Manual Local port only");
    Check(L::ManualAddress(L::Where::Lan, " 10.0.0.5:38290 ") == "10.0.0.5:38290", "Manual Lan trimmed");
}

static L::BrowsedLobby Browsed(const std::string& name, const std::string& token, bool joinable) {
    L::BrowsedLobby b;
    b.name = name;
    b.joinToken = token;
    b.engineAp = "0.6.8";
    b.admission = "open";
    b.joinable = joinable;
    b.seats.free = 1;
    b.seats.total = 3;
    return b;
}

static void ListRows() {
    L::ServerListing ok;
    ok.state = L::ServerListing::State::Ok;
    ok.address = "a:1";
    ok.serverName = "Friday";
    ok.lobbies = {Browsed("One", "t1", true), Browsed("Two", "t2", false)};
    L::ServerListing waiting;
    waiting.address = "b:2";
    L::ServerListing failed;
    failed.state = L::ServerListing::State::Failed;
    failed.address = "c:3";
    failed.failure.code = "rate-limited";
    L::ServerListing empty;
    empty.state = L::ServerListing::State::Ok;
    empty.address = "d:4";
    empty.serverName = "Quiet";
    const std::vector<L::ServerListing> all = {ok, waiting, failed, empty};
    const L::ListView view = L::MakeList(all);
    Check(view.rows.size() == 2 && view.rows[0].token == "t1" && view.rows[0].serverName == "Friday" &&
              view.rows[0].server == "a:1" && view.rows[0].seatsFree == 1 && view.rows[0].seatsTotal == 3,
          "MakeList: one row per lobby");
    Check(view.rows.size() == 2 && view.rows[0].joinable && !view.rows[1].joinable,
          "MakeList: non-joinable kept with joinable false");
    Check(view.lines.size() == 3, "MakeList: one line for each listing without rows");
    if (view.lines.size() == 3) {
        Check(view.lines[0].state == L::ListLine::State::Waiting && view.lines[0].title == "b:2",
              "Waiting line titled by the address");
        Check(view.lines[1].state == L::ListLine::State::Failed && view.lines[1].failure.code == "rate-limited",
              "Failed line keeps the problem");
        Check(view.lines[2].state == L::ListLine::State::Empty && view.lines[2].title == "Quiet",
              "Empty line titled by the server name");
    }
    Check(L::FollowPick(all, "a:1", "t1", "One") == "t1", "FollowPick: same token kept");
    Check(L::FollowPick(all, "a:1", "old", "Two") == "t2", "FollowPick: rotated token found by name");
    Check(L::FollowPick(all, "z:9", "t1", "One").empty(), "FollowPick: other server is gone");
    Check(L::FollowPick(all, "a:1", "old", "Missing").empty(), "FollowPick: gone gives empty");
}

// The saved seat keeps a token-joined lobby's full join token, so a restart can rejoin it (a lobby picked from the list).
static void SavedSeats(const std::filesystem::path& dir) {
    const std::string file = (dir / "seats-test.json").string();
    const std::string token(43, 'T'), key = "token:" + token.substr(0, 12);
    L::Seat::SetFile(file);
    L::Seat::Forget();
    L::Seat::Save("member-token", "m1", "127.0.0.1:38290", key, token);
    const L::Seat::SavedSeat seat = L::Seat::Current();
    Check(seat.token == "member-token" && seat.address == "127.0.0.1:38290" && seat.code == key, "a token seat is saved");
    Check(seat.joinToken == token && L::IsJoinToken(seat.joinToken), "the full join token is saved with a token seat");
    Check(!L::NormalizeLobbyCode(seat.code), "a token seat's key is not a lobby code");
    Check(!L::Seat::Matching("127.0.0.1:38290", key).token.empty(), "the token seat matches its address and key");
    L::Seat::Forget();
    Check(L::Seat::Current().token.empty(), "forgetting deletes the seat");
}

static bool Sends(const L::Step& step, const std::string& type) {
    for (const L::Effect& e : step.effects) {
        if (e.kind == L::Effect::Kind::Send && e.frame.value("type", "") == type) {
            return true;
        }
    }
    return false;
}

// A session welcomed with token "tok" and the world still to upload, and its first lobby.state: the world upload is in flight.
static L::Step Uploading() {
    L::Step step = L::OnConnected(L::NewSession(TestedPlan(""), false));
    L::Welcome welcome;
    welcome.memberId = "m_1";
    welcome.token = "tok";
    welcome.admission = L::Admission::Approved;
    welcome.need = { std::string(64, 'a') };
    step = L::Reduce(step.state, L::ServerMessage(welcome));
    return L::Reduce(step.state, L::ServerMessage(L::LobbyStateMsg()));
}

// Only the player's own Leave tells the server: Detach and a failed upload close the socket and keep the token.
static void LeaveRules() {
    const L::Step up = Uploading();
    Check(up.state.current && up.state.token == "tok", "the test session is not uploading");
    const L::Step detached = L::Detach(up.state);
    Check(!Sends(detached, "leave"), "Detach sent leave");
    Check(detached.state.token == "tok" && !detached.state.forgetToken, "Detach dropped the token");
    L::ErrorMsg error;
    error.re = up.state.current->seq;
    error.code = "upload-failed";
    const L::Step failed = L::Reduce(up.state, L::ServerMessage(error));
    Check(failed.state.phase == L::LobbyPhase::Failed, "an upload error did not fail the session");
    Check(!Sends(failed, "leave"), "an upload error sent leave");
    Check(failed.state.token == "tok" && !failed.state.forgetToken, "an upload error cleared the token");
    const L::Step left = L::Leave(up.state);
    Check(Sends(left, "leave"), "Leave did not send leave");
    Check(left.state.token.empty() && left.state.forgetToken, "Leave did not clear the token");
}

static bool Reconnects(const L::Step& step) {
    return std::any_of(step.effects.begin(), step.effects.end(),
                       [](const L::Effect& e) { return e.kind == L::Effect::Kind::ReconnectIn && e.delaySec >= 1 && e.delaySec <= 15; });
}

// Archipelia closed and opened again while its room is played (I-110): the link is opened again for as long as it takes, the
// seat's token resumes it, and the repeated lobby.started hands the room over again.
static void ReconnectRules() {
    L::Step step = L::Reduce(Uploading().state, L::ServerMessage(L::StartedMsg()));
    Check(step.state.phase == L::LobbyPhase::Started, "lobby.started did not start the session");
    for (int i = 0; i < 40; ++i) {
        step = L::OnClosed(step.state, 0, i == 0);
        Check(Reconnects(step) && step.state.reconnecting, "a closed link was not opened again after the start");
    }
    step = L::OnConnected(step.state);
    Check(Sends(step, "hello") && !step.state.reconnecting, "the link is open again and no hello was sent");
    Check(step.state.token == "tok", "the reconnect lost the token");
    L::Welcome welcome;
    welcome.memberId = "m_1";
    welcome.token = "tok";
    welcome.resumed = true;
    welcome.admission = L::Admission::Approved;
    step = L::Reduce(step.state, L::ServerMessage(welcome));
    step = L::Reduce(step.state, L::ServerMessage(L::StartedMsg()));
    Check(step.state.phase == L::LobbyPhase::Started, "the repeated lobby.started did not start the session again");
    Check(std::any_of(step.effects.begin(), step.effects.end(), [](const L::Effect& e) { return e.kind == L::Effect::Kind::RoomReady; }),
          "the repeated lobby.started did not hand the room over");
    const L::Step replaced = L::OnClosed(step.state, 4412, true);
    Check(replaced.state.phase == L::LobbyPhase::Failed && !Reconnects(replaced), "a replaced session was opened again");
    L::Problem problem;
    problem.code = "tls-certificate-rejected";
    Check(L::Abort(step.state, problem).state.phase == L::LobbyPhase::Failed, "a refused certificate did not end the session");
    const L::Step fresh = L::OnClosed(L::NewSession(TestedPlan(""), false), 0, false);
    Check(fresh.state.phase == L::LobbyPhase::Failed, "a first join that reached nothing did not fail");
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::printf("usage: lobby_test <fixtures-dir>\n");
        return 2;
    }
    const std::filesystem::path dir = argv[1];
    ParseAllFixtures(dir);
    FileDownloadFixture(dir);
    FetchRules();
    SmallThings();
    VersionRange();
    SourcePlans();
    ListRows();
    ZipManifests(argv[2]);
    SavedSeats(argv[2]);
    LeaveRules();
    ReconnectRules();
    std::printf(gFails == 0 ? "lobby_test: ok\n" : "lobby_test: %d failed\n", gFails);
    return gFails == 0 ? 0 : 1;
}
