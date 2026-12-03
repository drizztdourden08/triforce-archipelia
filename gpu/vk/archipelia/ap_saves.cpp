// Archipelia: the save list's side of a room (see ap_saves.h). The rule is the host's own (ap_bind.h), read here from the
// same binding files.
#include "ap_saves.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <mutex>
#include "../save_file_rows.h"
#include "../../../host/archipelia/ap_bind.h"
#include "ap_build.h"     // active_seed_key
#include "ap_service.h"   // room_info

namespace ap {
namespace {
constexpr int kFiles = save_file_rows::kSlots;
struct File { bool saved = false; ApBinding bound{}; int verdict = AP_BIND_FREE; std::string tag, why; };
struct State {
    File file[kFiles];
    int shown = -1;
    std::string own_mod_seed;     // (looked for once, when the service has not said)
    bool looked = false;
    std::string key;              // (what the verdicts were made for: the room and the seed)
    std::string header;
};
std::mutex g_mu;
State g;

/// A file's folder from its pictures' path, "<folder><sep>save<sep><uid><sep>slot_" (host/save_files.c name_files): its
/// last three parts off. "" when it is not one
std::string folder_of(const char* picture) {
    std::string p = picture;
    for (int i = 0; i < 3; i++) {
        const size_t cut = p.find_last_of("/\\");
        if (cut == std::string::npos || cut == 0) return std::string();
        p.resize(cut);
    }
    return p;
}

ApBinding read_binding(const char* picture) {
    ApBinding b{};
    const std::string dir = folder_of(picture);
    if (dir.empty()) return b;
    const char sep = dir.find('\\') != std::string::npos ? '\\' : '/';
    FILE* f = std::fopen((dir + sep + AP_BIND_FILE).c_str(), "rb");
    if (!f) return b;
    char text[1024];
    const size_t n = std::fread(text, 1, sizeof text - 1, f);
    std::fclose(f);
    text[n] = 0;
    ap_bind_parse(text, &b);
    return b;
}


/// What a file's card says, and why it is refused, for its verdict
void judge(File& f, bool in_room, const std::string& seed) {
    f.verdict = ap_bind_verdict(&f.bound, f.saved, in_room, seed.c_str());
    char why[256];
    ap_bind_why(f.verdict, &f.bound, why, sizeof why);
    f.why = why;
    if (f.bound.seed[0]) {   // a bound file always names its room, game and seed, joined or not: "test 3 · OOTRR · seed 69b7fefe972b"
        f.tag = f.bound.room[0] ? std::string(f.bound.room) + " \xc2\xb7 " : std::string();
        f.tag += std::string(f.bound.game[0] ? f.bound.game : "Archipelago") + " \xc2\xb7 seed " + f.bound.seed;
    } else if (f.saved) {
        f.tag = in_room ? "Not this room's: saves made outside any room" : "";
    } else {
        f.tag = in_room ? "Empty: it becomes this room's when played" : "";
    }
}
}  // namespace

void saves_update(const save_file_rows::List& files, const std::string& mods_folder, bool force) {
    const RoomInfo room = room_info();
    std::lock_guard<std::mutex> l(g_mu);
    if (!g.looked) g.looked = true, g.own_mod_seed = active_seed_key(mods_folder);
    const std::string mod_seed = !room.mod_seed.empty() ? room.mod_seed : g.own_mod_seed;
    const bool in_room = room.in_room || !mod_seed.empty();
    const std::string seed = !room.seed.empty() ? room.seed : mod_seed;
    const int shown = std::min(files.shown(), kFiles);
    const std::string key = std::to_string(in_room) + seed + "|" + room.slot + "|" + room.label;
    if (force || shown != g.shown) {
        for (int i = 0; i < kFiles; i++) {
            File& f = g.file[i];
            f.saved = i < shown && files.saved(i) && files.pictures[i][0];
            f.bound = i < shown && files.pictures[i][0] ? read_binding(files.pictures[i]) : ApBinding{};
        }
        g.shown = shown;
    } else if (key == g.key) {
        return;
    }
    g.key = key;
    for (File& f : g.file) judge(f, in_room, seed);
    if (!room.in_room && mod_seed.empty()) g.header.clear();
    else if (!room.in_room) g.header = "OOTRR seed " + mod_seed + " (no room joined)";
    else g.header = (room.label.empty() ? std::string() : room.label + " | ") + room.game + (seed.empty() ? " | seed not known yet" : " seed " + seed) +
                    (room.slot.empty() ? "" : " | slot " + room.slot);
}

bool save_blocked(int file) {
    std::lock_guard<std::mutex> l(g_mu);
    return file >= 0 && file < kFiles && (g.file[file].verdict == AP_BIND_OTHER || g.file[file].verdict == AP_BIND_PROGRESS);
}
std::string save_tag(int file) { std::lock_guard<std::mutex> l(g_mu); return file >= 0 && file < kFiles ? g.file[file].tag : std::string(); }
std::string save_why(int file) { std::lock_guard<std::mutex> l(g_mu); return file >= 0 && file < kFiles ? g.file[file].why : std::string(); }
std::string saves_header() { std::lock_guard<std::mutex> l(g_mu); return g.header; }
}  // namespace ap
