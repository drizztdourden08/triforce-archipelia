// Archipelia P2a: records, slot_data, bridge (scripted events), settings, error texts, hints, sha256, base64.
// argv[1]: a vectors file the driver computed with Python's hashlib/base64 (no hand-typed hashes). Prints PASS.
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "ap_bridge.h"
#include "ap_build.h"
#include "ap_build_log.h"
#include "ap_errors.h"
#include "ap_hints.h"
#include "ap_records.h"
#include "ap_reported.h"
#include "ap_settings.h"
#include "ap_slotdata.h"
#include "ap_start_checks.h"
#include "net/base64.h"
#include "net/sha256.h"

using namespace ap;
static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)
#define CHECK_EQ(a, b) do { auto x_ = (a); auto y_ = (b); if (!(x_ == y_)) { std::printf("FAIL line %d: %s == %s\n", __LINE__, #a, #b); failures++; } } while (0)

static std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out; std::string cur;
    for (char c : s) { if (c == sep) { out.push_back(cur); cur.clear(); } else cur += c; }
    out.push_back(cur);
    return out;
}
static std::string unhex(const std::string& h) {
    std::string out;
    for (size_t i = 0; i + 1 < h.size(); i += 2) out += (char)std::stoi(h.substr(i, 2), nullptr, 16);
    return out;
}

static void vectors(const char* path) {   // lines: sha<TAB>hexdata<TAB>digest | b64<TAB>hexdata<TAB>text | key<TAB>expected<TAB>part...
    std::ifstream f(path);
    CHECK(f.good());
    std::string line; int n = 0;
    while (std::getline(f, line)) {
        auto p = split(line, '\t');
        if (p.size() < 3) continue;
        n++;
        if (p[0] == "sha") CHECK_EQ(sha256_hex(unhex(p[1])), p[2]);
        else if (p[0] == "b64") {
            std::string back;
            CHECK_EQ(base64_encode(unhex(p[1])), p[2]);
            CHECK(base64_decode(p[2], back) && back == unhex(p[1]));
        } else if (p[0] == "key") CHECK_EQ(record_key(std::vector<std::string>(p.begin() + 2, p.end())), p[1]);
    }
    CHECK(n > 20);
    std::string back;
    CHECK(!base64_decode("ab!d", back));
}

static void entries() {
    std::vector<ReceivedItem> items = {{100, 7, 2}, {101, kLocationStart, 1}, {102, kLocationCheat, 1},
                                       {102, kLocationCheat, 1}, {101, kLocationStart, 1}, {103, kLocationCheat, 1}};
    std::map<int64_t, std::vector<std::string>> spare = {{102, {"aaaaaaaaaaaa"}}};
    std::vector<LostItem> lost;
    auto e = received_entries(items, spare, &lost);
    CHECK_EQ(e.size(), (size_t)5);
    CHECK_EQ(e[0].key, record_key_item(2, 7));
    CHECK_EQ(e[1].key, record_key({"start", "0"}));
    CHECK(e[2].key.empty() && e[2].nth == 0 && e[3].key.empty() && e[3].nth == 1);   // server items: the host allots
    CHECK_EQ(e[4].key, record_key_start(1));
    CHECK_EQ(lost.size(), (size_t)1);                       // 103 (no spare record at all)
    CHECK(lost[0].item == 103 && lost[0].before == 0);
}

static SlotData slotdata() {
    auto j = nlohmann::json::parse(R"({"seed_key":"abc123","app":"x","ids":{"A":10,"B":"11","C":12,"D":13},
      "detect":{"A":[["F1","Shared"],[]],"B":[[],["99"]],"C":[["Shared","HavePlayedGetEvent.Z"],[]],"D":[["IsGoldSkullDead.1"],[]],"E":[["Q"],[]]},
      "spare":{"102":["k1","k2"]},"quiet":["qq"]})");
    SlotData sd; std::string err;
    CHECK(parse_slot_data(j, sd, err));
    CHECK_EQ(sd.seed_key, std::string("abc123"));
    CHECK_EQ(sd.detect.size(), (size_t)2);                  // C: only shared/other flags; D: other flag; E: no id
    CHECK(sd.detect[0].id == 10 && sd.detect[0].flags == std::vector<std::string>{"F1"});
    CHECK(sd.detect[1].id == 11 && sd.detect[1].keys == std::vector<std::string>{"99"});
    CHECK(sd.unknown == 1 && sd.unknown_example == "E");
    CHECK(sd.spare.at(102).size() == 2 && sd.quiet.count("qq"));
    SlotData none;
    CHECK(!parse_slot_data(nlohmann::json::parse(R"({"seed_key":"x"})"), none, err) && err == "not an OOTRR Archipelago room");
    return sd;
}

struct Fake : BridgeSink {
    std::vector<std::string> down, con, notes, states; std::vector<int64_t> checks; int goals = 0, dl = 0;
    void to_host(const std::string& l) override { down.push_back(l); }
    void console(const std::string& t) override { con.push_back(t); }
    void notice(const std::string& t) override { notes.push_back(t); }
    void location_checks(const std::vector<int64_t>& i) override { checks.insert(checks.end(), i.begin(), i.end()); }
    std::vector<int64_t> scouted;
    void scout(const std::vector<int64_t>& i) override { scouted.insert(scouted.end(), i.begin(), i.end()); }
    void goal() override { goals++; }
    void deathlink_out() override { dl++; }
    void game_state(const std::string& s) override { states.push_back(s); }
    std::string item_name(int64_t i) override { return "I" + std::to_string(i); }
};

static void bridge(SlotData sd) {
    std::string k1 = record_key_item(2, 3), k2 = record_key_start(0);
    sd.quiet = {k2};
    Fake f; Bridge b(f);
    b.begin(sd, {}, {10, 11, 12});
    CHECK_EQ(f.down, (std::vector<std::string>{"S\tabc123\t1"}));
    b.on_items({{5, 3, 2}, {6, kLocationStart, 1}}, 0);
    CHECK_EQ(f.down.size(), (size_t)1);                      // nothing before the watch list went down
    b.on_host_line("H\t1\tnomod");
    CHECK(!b.active() && f.states == std::vector<std::string>{"nomod"});
    b.on_host_line("H\t1\tlinked");
    CHECK_EQ(f.down, (std::vector<std::string>{"S\tabc123\t1", "L\t10\tF1\t", "L\t11\t\t99", "E", "D\t" + k1 + "\t0", "D\t" + k2 + "\t1"}));
    f.down.clear();
    b.on_host_line("C\t11");
    CHECK_EQ(f.checks, (std::vector<int64_t>{11}));
    b.on_checked({10});
    CHECK_EQ(f.down, (std::vector<std::string>{"A\t10"}));
    f.down.clear();
    b.on_host_line("W");
    CHECK(f.goals == 1 && f.down == std::vector<std::string>{"A\t0"} && b.goal_reached());
    f.down.clear();
    b.on_items({{7, 4, 2}}, 2);
    CHECK_EQ(f.down, (std::vector<std::string>{"D\t" + record_key_item(2, 4) + "\t0"}));
    f.down.clear();
    b.on_host_line("T\t" + k1);
    CHECK(f.notes.size() == 1 && f.notes[0] == "Received I5");
    b.on_host_line("Y");
    CHECK_EQ(f.dl, 1);
    b.on_deathlink("bob");
    b.on_reconnect({10, 11});
    b.link(true); b.pause(true); b.skip(k1, true); b.skip(k1, false);
    b.end();
    CHECK_EQ(f.down, (std::vector<std::string>{"K\tbob", "A\t10,11", "R", "N\tkeep", "P\t1", "Z\t" + k1, "G\t" + k1, "X"}));
    b.on_host_line("garbage\tx");                            // unknown kind: ignored, no crash
    b.on_host_line("");
    CHECK(!f.con.empty());                                   // the empty line was reported
}

static void owed(SlotData sd) {   // I-117: our own item at a location checked in the room goes down on a spare record
    sd.spare = {{5, {"aaaaaaaaaaaa", "bbbbbbbbbbbb"}}};
    sd.quiet.clear();
    Fake f; Bridge b(f);
    b.begin(sd, {10}, {11});
    CHECK_EQ(f.scouted, (std::vector<int64_t>{10}));
    b.on_scouted({{5, 10, 1}, {5, 11, 2}}, 1);             // 11 holds another player's item
    CHECK_EQ(f.down.size(), (size_t)1);                      // held until the watch list went down
    b.on_items({{5, kLocationCheat, 1}}, 0);                 // a server item, told apart for the host
    f.down.clear();
    b.on_host_line("H\t1\tlinked");
    CHECK(std::find(f.down.begin(), f.down.end(), "V\t-5001\taaaaaaaaaaaa,bbbbbbbbbbbb\t0\tI5") != f.down.end());
    CHECK(std::find(f.down.begin(), f.down.end(), "O\t10\tF1\t\tbbbbbbbbbbbb,aaaaaaaaaaaa\t0\t\tI5") != f.down.end());
}

static void reported() {   // what the server lacks is sent again at each connection, for the same seed and slot only
    Reported r;
    r.enter("seed\tMe");
    r.add({10, 11}); r.add({12}); r.goal = true;
    CHECK_EQ(r.lacking({11}), (std::vector<int64_t>{10, 12}));
    r.enter("seed\tMe");
    CHECK_EQ(r.lacking({}), (std::vector<int64_t>{10, 11, 12}));
    CHECK(r.lacking({10, 11, 12}).empty() && r.goal);
    r.enter("seed\tOther");
    CHECK(r.lacking({}).empty() && !r.goal);
}

static void misc() {
    ApSettings s; s.mode = Mode::Lobby; s.server = "h:1"; s.slot = "Me"; s.password = "secret"; s.lobby_url = "u";
    s.preset = "p"; s.settings_string = "abc=def"; s.deathlink = true; s.auto_connect = false;
    std::string t = settings_to_text(s);
    CHECK(t.find("secret") == std::string::npos);
    ApSettings r = settings_from_text(t);
    CHECK(r.mode == Mode::Lobby && r.server == "h:1" && r.slot == "Me" && r.password.empty() && r.settings_string.empty() &&
          r.deathlink && !r.auto_connect && settings_from_text("auto_connect=0\n").auto_connect && r.preset.empty() && r.lobby_url == "u");   // (the preset and string live in randomizer.json)
    CHECK(settings_from_text("preset=p\nsettings_string=abc\n").preset == "p" &&
          settings_from_text("settings_string=abc\n").settings_string == "abc");   // (an old file is still read, for the migration)
    CHECK(refusals_text({"InvalidPassword"}).find("password") != std::string::npos);
    ErrorInfo e; e.code = "weird"; e.message = "server words";
    CHECK_EQ(lobby_error_text(e), std::string("server words"));
    e.code = "rate-limited"; e.retry_after = 7;
    CHECK(lobby_error_text(e).find("Wait 7 seconds") != std::string::npos);
    auto a = build_args("p.apootrr", "G", "M", "abc");
    CHECK(a.size() == 7 && a[0] == "ap-build" && a[4] == "Archipelia abc" && a[5] == "--host" && a[6] == "nx2navi");
    CHECK_EQ(mod_folder_name("abc"), std::string("~Archipelia abc"));
    CHECK_EQ(clean_build_log(std::string("a\n") + kOotrrLinkWarning + "\nb\n"), std::string("a\n") + kOwnLinkNote + "\nb\n");
    HintNames n{[](int p) { return "P" + std::to_string(p); }, [](int64_t i, int) { return "It" + std::to_string(i); },
                [](int64_t l, int) { return "Lo" + std::to_string(l); }};
    auto h = parse_hints(nlohmann::json::parse(R"([{"receiving_player":1,"finding_player":2,"location":5,"item":9,"found":true,"entrance":"E"}])"), n);
    CHECK(h.size() == 1 && h[0].finder == "P2" && h[0].receiver == "P1" && h[0].item == "It9" && h[0].location == "Lo5" && h[0].found);
}

// I-97: the settings of the seed's patch decide the checks given at a New Game
static void start_checks() {
    const std::string patch = R"({"settings":"OOTRR1-x","location_ids":{"HC Zeldas Letter":309,"Song from Impa":310,"Other":5}})";
    std::vector<int64_t> ids;
    std::string err;
    CHECK(start_checks_of(patch, "log line\n{\"settings\":{\"skip_child_zelda\":true}}", ids, err) && ids == std::vector<int64_t>({309, 310}));
    CHECK(start_checks_of(patch, "{\"settings\":{\"skip_child_zelda\":false}}", ids, err) && ids.empty());
    CHECK(!start_checks_of(patch, "not json", ids, err));
}

int main(int argc, char** argv) {
    if (argc < 2) { std::printf("usage: client_test vectors.txt\n"); return 2; }
    vectors(argv[1]);
    entries();
    bridge(slotdata());
    owed(slotdata());
    reported();
    misc();
    start_checks();
    if (failures) { std::printf("%d failure(s)\n", failures); return 1; }
    std::printf("PASS\n");
    return 0;
}
