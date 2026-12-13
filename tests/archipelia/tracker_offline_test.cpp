// Archipelia: the Tracker with no room (gpu/vk/archipelia/tracker, docs/archipelia/tracker.md "Without a room"): the seed found in
// the mods folder and its patch, the received items kept on disk (missing and damaged files read as none), the store's list kept
// across the room connecting, the panel's header fade. Prints "tracker offline ok".
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include "tracker/trk_buy.h"
#include "tracker/trk_hinted.h"
#include "tracker/trk_offline.h"
#include "tracker/trk_panel.h"
#include "tracker/trk_patch.h"
#include "tracker/trk_received.h"
#include "tracker/trk_shown_name.h"
#include "tracker/trk_store.h"

namespace fs = std::filesystem;
static int failed;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static void le(std::string& z, unsigned v, int bytes) { for (int i = 0; i < bytes; i++) z += static_cast<char>((v >> (8 * i)) & 0xff); }
// a zip of one stored entry, as the real .apootrr's patch.json is (the reader does not check the CRC)
static std::string stored_zip(const std::string& name, const std::string& data) {
    std::string z;
    le(z, 0x04034b50, 4), le(z, 20, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 4), le(z, 0, 4);
    le(z, (unsigned)data.size(), 4), le(z, (unsigned)data.size(), 4), le(z, (unsigned)name.size(), 2), le(z, 0, 2);
    z += name + data;
    const unsigned central = (unsigned)z.size();
    le(z, 0x02014b50, 4), le(z, 20, 2), le(z, 20, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 4), le(z, 0, 4);
    le(z, (unsigned)data.size(), 4), le(z, (unsigned)data.size(), 4), le(z, (unsigned)name.size(), 2);
    le(z, 0, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 2), le(z, 0, 4), le(z, 0, 4);
    z += name;
    const unsigned size = (unsigned)z.size() - central;
    le(z, 0x06054b50, 4), le(z, 0, 2), le(z, 0, 2), le(z, 1, 2), le(z, 1, 2), le(z, size, 4), le(z, central, 4), le(z, 0, 2);
    return z;
}
static void write(const fs::path& p, const std::string& text) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::ofstream(p, std::ios::binary) << text;
}

int main() {
    const fs::path dir = fs::temp_directory_path() / "triforce-tracker-offline-test";
    std::error_code ec;
    fs::remove_all(dir, ec);
    ap::Paths paths = ap::make_paths((dir / "game").string(), "");
    const std::string mods = (dir / "mods").string();
    fs::create_directories(mods, ec);

    // no "~Archipelia <seed>" folder: no seed; the folder without its patch: said with the seed's name; then the patch: found
    ap::trk::OfflineSeed seed;
    CHECK(ap::trk::find_offline(paths, mods, seed) == ap::trk::Offline::NoSeed);
    fs::create_directories(fs::path(mods) / "~Archipelia 1dfbc2eff3f0" / "ootrr", ec);
    CHECK(ap::trk::find_offline(paths, mods, seed) == ap::trk::Offline::NoPatch);
    CHECK(seed.seed_key == "1dfbc2eff3f0" && seed.error.find("1dfbc2eff3f0") != std::string::npos);
    write(paths.patches / "damaged.apootrr", "not a zip");   // (a file that is no patch of the seed is not its patch)
    CHECK(ap::trk::find_offline(paths, mods, seed) == ap::trk::Offline::NoPatch);
    const std::string json = "{\"format\":\"ootrr-ap-patch\",\"settings\":\"OOTRR1-CAAQ\",\"seed\":\"7\",\"seed_key\":\"1dfbc2eff3f0\","
        "\"location_ids\":{\"HC Zeldas Letter\":309,\"Song from Impa\":310},\"placements\":{\"HC Zeldas Letter\":\"Bow\"},"
        "\"foreign\":{\"Song from Impa\":{\"item\":\"Sword\",\"player\":\"Other\",\"progression\":true}}}";
    write(paths.patches / "1dfbc2eff3f0.apootrr", stored_zip("patch.json", json));
    CHECK(ap::trk::find_offline(paths, mods, seed) == ap::trk::Offline::Found && seed.patch.filename() == "1dfbc2eff3f0.apootrr");

    // the patch gives the rows with no room: names, ids, items, the seed's key
    ap::trk::SeedInfo info;
    std::string error;
    CHECK(ap::trk::read_patch(seed.patch.string(), info, error) && info.locs.size() == 2 && info.seed_key == "1dfbc2eff3f0");
    CHECK(info.settings == "OOTRR1-CAAQ" && info.seed == "7");

    // the received items: written as they arrive, read back; missing, cut short or altered files read as none
    const fs::path run = ap::trk::run_dir(paths, "1dfbc2eff3f0");
    CHECK(run.parent_path().filename() == "runs" && run.filename() == "1dfbc2eff3f0");
    CHECK(ap::trk::run_dir(paths, "../x").filename() == ".._x");   // (no way out of the runs folder)
    CHECK(ap::trk::received_load(run).empty());
    ap::trk::received_save(run, {"Bow", "Bombs (10)", "Bow"});
    CHECK(ap::trk::received_load(run) == std::vector<std::string>({"Bow", "Bombs (10)", "Bow"}));
    ap::trk::received_save(run, {});
    CHECK(ap::trk::received_load(run).empty());
    write(run / "received.txt", "received-items 1\ncount 3\nBow\nBombs (10)\n");   // (cut short)
    CHECK(ap::trk::received_load(run).empty());
    write(run / "received.txt", "received-items 1\ncount x\nBow\n");
    CHECK(ap::trk::received_load(run).empty());
    write(run / "received.txt", "garbage");
    CHECK(ap::trk::received_load(run).empty());
    write(run / "received.txt", "");
    CHECK(ap::trk::received_load(run).empty());

    // the store: the list made with no room stands until the room replaces it; a room of the same seed keeps what was computed
    // (no empty or unknown list between), another seed's list starts clean; the standing line goes with the list
    ap::trk::Store st;
    std::vector<ap::trk::Loc> rows(2);
    rows[0].name = "HC Zeldas Letter", rows[1].name = "Song from Impa";
    st.begin(ap::trk::Source::Archipelago, rows);
    st.set_standing("Not connected to the room: showing what this PC knows.");
    st.set_held({{"Bow", 1}});
    st.set_access(st.gen(), {ap::trk::Access::Available, ap::trk::Access::Locked}, {0, 1});
    CHECK(st.snapshot().status == "Not connected to the room: showing what this PC knows.");   // (a recompute does not clear it)
    st.set_status("the export failed");
    CHECK(st.snapshot().status.find("Not connected") == 0 && st.snapshot().status.find("export failed") != std::string::npos);
    st.begin(ap::trk::Source::Archipelago, rows, true);
    CHECK(st.snapshot().status.empty());
    CHECK(st.snapshot().locs.size() == 2 && st.snapshot().locs[0].access == ap::trk::Access::Available && st.snapshot().locs[1].sphere == 1);
    CHECK(st.take_work().held.count("Bow") == 1);
    st.begin(ap::trk::Source::Archipelago, rows);
    CHECK(st.snapshot().locs[0].access == ap::trk::Access::Unknown && st.take_work().held.empty());

    // the items held: in a room the received ones and our own finds (the room never sends those back), not another player's;
    // without a room (a local seed) our own finds alone
    rows[0].ap_id = 1, rows[0].item = "Bow", rows[1].ap_id = 2, rows[1].item = "Hookshot", rows[1].own = false;
    st.begin(ap::trk::Source::Archipelago, rows);
    st.set_held({{"Bow", 1}});
    CHECK(st.held() == (std::map<std::string, int>{{"Bow", 1}}));
    st.set_checked_ids({1, 2});
    CHECK(st.held() == (std::map<std::string, int>{{"Bow", 2}}));
    st.begin(ap::trk::Source::Local, rows);
    st.set_checked_names(st.gen(), {"HC Zeldas Letter"});
    CHECK(st.held() == (std::map<std::string, int>{{"Bow", 1}}));

    // the panel's header: none while it does not run; fades in after its first frames
    CHECK(ap::trk::panel_page() == ap::trk::kPanelNone && ap::trk::panel_fade().names == 0.0f);
    ap::trk::panel_set(3);
    CHECK(ap::trk::panel_page() == ap::trk::kPanelMap && ap::trk::panel_fade().names == 0.0f);
    std::this_thread::sleep_for(std::chrono::milliseconds(400));
    CHECK(ap::trk::panel_page() == ap::trk::kPanelMap && ap::trk::panel_fade().names == 1.0f && ap::trk::panel_fade().band == 1.0f);   // (a hitch: no frame of the game came, the panel stays)
    ap::trk::panel_set(3);
    CHECK(ap::trk::panel_fade().names == 1.0f);   // (and does not come in anew after it)
    // a page gap with the frame running: the page stays as it was, nothing fades
    for (int i = 0; i < 5; i++) {   // (100 ms: the page, told 250 ms ago at most, still stands)
        ap::trk::panel_frame(), ap::trk::panel_set(4);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    CHECK(ap::trk::panel_page() == ap::trk::kPanelMap && ap::trk::panel_fade().names == 1.0f && ap::trk::panel_fade().band == 1.0f);
    ap::trk::panel_set(2);   // (the page named: the frame's run goes on, no new run)
    CHECK(ap::trk::panel_page() == ap::trk::kPanelThreads && ap::trk::panel_fade().names == 1.0f);
    ap::trk::panel_set(3);
    // the pieces of the fade: the band opaque by 35 ms, the names from 30 to 230 ms, both out from 60 ms after the last frame
    CHECK(ap::trk::fade_of(0, 0).band == 0.0f && ap::trk::fade_of(0, 0).names == 0.0f);
    CHECK(ap::trk::fade_of(35, 0).band == 1.0f && ap::trk::fade_of(35, 0).names > 0.0f && ap::trk::fade_of(35, 0).names < 0.05f);
    CHECK(std::fabs(ap::trk::fade_of(100, 0).names - 0.35f) < 0.001f && ap::trk::fade_of(100, 0).band == 1.0f);
    CHECK(ap::trk::fade_of(230, 0).names == 1.0f && ap::trk::fade_of(230, 60).names == 1.0f);
    CHECK(ap::trk::fade_of(1000, 135).band == 0.5f && ap::trk::fade_of(1000, 210).names == 0.0f);
    // paused: told each frame a pause screen runs, gone once the game has shown frames without it for 150 ms
    CHECK(!ap::trk::paused());
    ap::trk::paused_set();
    CHECK(ap::trk::paused());
    for (int i = 0; i < 5; i++) ap::trk::panel_frame();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    CHECK(!ap::trk::paused());
    for (int i = 0; i < 5; i++) ap::trk::panel_frame();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    CHECK(ap::trk::panel_page() == ap::trk::kPanelNone && ap::trk::panel_fade().band == 0.0f);   // (the game went on without it)
    ap::trk::panel_set(3);   // (a frame after a gap: a new run, fading in again)
    CHECK(ap::trk::panel_fade().names == 0.0f);
    // the chosen plate: whole as the panel comes, timed from the page's change, and not touched by the pages under the Tracker
    CHECK(ap::trk::panel_turned() == 0);
    ap::trk::panel_set(2);
    const int64_t turned = ap::trk::panel_turned();
    CHECK(turned > 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    ap::trk::panel_set(2);
    CHECK(ap::trk::panel_turned() == turned);
    ap::trk::panel_note(true);
    const int64_t opened = ap::trk::panel_turned();
    CHECK(opened > turned);
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    ap::trk::panel_set(3);
    CHECK(ap::trk::panel_turned() == opened);
    ap::trk::panel_note(false);
    ap::trk::panel_set(0);
    CHECK(ap::trk::panel_page() == ap::trk::kPanelNone);

    // the hinted checks: kept per seed folder and slot (another slot, a damaged or missing file reads as none), and a hint marks only
    // the store's check with that id, which a new seed forgets
    const fs::path hrun = ap::trk::run_dir(paths, "hintseed");
    CHECK(ap::trk::hinted_load(hrun, "Link").empty());
    ap::trk::hinted_save(hrun, "Link", {7, 9});
    CHECK(ap::trk::hinted_load(hrun, "Link") == std::set<int64_t>({7, 9}));
    CHECK(ap::trk::hinted_load(hrun, "Zelda").empty());
    CHECK(ap::trk::hinted_load(hrun, "").empty());
    write(hrun / "hinted.txt", "hinted-locations 1\nslot Link\ncount 2\n7\n");   // (cut short)
    CHECK(ap::trk::hinted_load(hrun, "Link").empty());
    write(hrun / "hinted.txt", "hinted-locations 1\nslot Link\ncount 1\nx\n");
    CHECK(ap::trk::hinted_load(hrun, "Link").empty());
    ap::trk::Store hs;
    std::vector<ap::trk::Loc> hl(2);
    hl[0].name = "A", hl[0].ap_id = 7, hl[1].name = "B", hl[1].ap_id = 8;
    hs.begin(ap::trk::Source::Archipelago, hl);
    hs.set_hinted({7, 99});
    CHECK(hs.snapshot().locs[0].hinted && !hs.snapshot().locs[1].hinted);
    hs.begin(ap::trk::Source::Archipelago, hl, true);   // (the same seed again: the hint stays)
    CHECK(hs.snapshot().locs[0].hinted);
    hs.begin(ap::trk::Source::Archipelago, hl);          // (another seed: it does not)
    CHECK(!hs.snapshot().locs[0].hinted && !hs.snapshot().locs[1].hinted);

    // buying a hint: offered, asked, sent once, refused or done; a stray press, a move or B never spends
    using namespace ap::trk;
    BuyFacts f;
    f.room = f.online = f.known = true, f.points = 20, f.cost = 10;
    Buy b;
    CHECK(buy_why(b, f) == BuyWhy::Ok);
    CHECK(buy_press(b, 7, f, 100) == BuyStep::Asked && b.phase == BuyPhase::Confirm);
    buy_cursor(b, 8);
    CHECK(b.phase == BuyPhase::Idle);                                   // (the cursor moved: the question is dropped)
    CHECK(buy_press(b, 8, f, 100) == BuyStep::Asked);
    buy_cancel(b);
    CHECK(b.phase == BuyPhase::Idle);                                   // (B)
    CHECK(buy_press(b, 7, f, 100) == BuyStep::Asked);
    CHECK(buy_press(b, 8, f, 100) == BuyStep::Asked && b.id == 8);       // (a press on another check asks again, never sends)
    CHECK(buy_press(b, 8, f, 100) == BuyStep::Send && b.phase == BuyPhase::Sent);
    CHECK(buy_why(b, f) == BuyWhy::Waiting && buy_press(b, 8, f, 101) == BuyStep::None);   // (never twice while waiting)
    buy_settle(b, false, 200);
    CHECK(b.phase == BuyPhase::Sent);
    buy_refused(b, "You have no points");
    CHECK(b.phase == BuyPhase::Idle && b.refusal == "You have no points");
    CHECK(buy_press(b, 8, f, 300) == BuyStep::Asked && b.refusal.empty());
    CHECK(buy_press(b, 8, f, 300) == BuyStep::Send);
    buy_settle(b, true, 400);
    CHECK(b.phase == BuyPhase::Idle && b.refusal.empty());               // (done: the check is hinted)
    CHECK(buy_press(b, 8, f, 500) == BuyStep::Asked && buy_press(b, 8, f, 500) == BuyStep::Send);
    buy_settle(b, false, 500 + kBuyAnswerMs);
    CHECK(b.phase == BuyPhase::Idle && !b.refusal.empty());              // (no answer in time)
    BuyFacts g = f;
    Buy c2;
    g.points = 5;
    CHECK(buy_why(c2, g) == BuyWhy::NoPoints && buy_press(c2, 7, g, 0) == BuyStep::None);
    g = f, g.online = false;
    CHECK(buy_why(c2, g) == BuyWhy::Offline);
    g = f, g.room = false;
    CHECK(buy_why(c2, g) == BuyWhy::NoRoom);
    g = f, g.checked = true;
    CHECK(buy_why(c2, g) == BuyWhy::Checked);
    g = f, g.hinted = true;
    CHECK(buy_why(c2, g) == BuyWhy::Hinted);
    CHECK(buy_press(c2, 7, f, 0) == BuyStep::Asked);
    g = f, g.points = 0;                                                  // (the points fell before the second press: nothing is sent)
    CHECK(buy_press(c2, 7, g, 0) == BuyStep::None && c2.phase == BuyPhase::Idle);

    // the names the remake proves wrong are written anew; any other stays as the room has it
    CHECK(ap::trk::shown_name("Bottom of the Well Front Center Bombable Chest") == "Bottom of the Well Front Center Crawlspace Chest");
    CHECK(ap::trk::shown_name("Bottom of the Well Map Chest") == "Bottom of the Well Map Chest");

    fs::remove_all(dir, ec);
    if (failed) return 1;
    std::printf("tracker offline ok\n");
    return 0;
}
