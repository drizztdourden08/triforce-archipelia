// Archipelia: the stages after the lobby's start (and the server's way in): the stage as a sentence, what happens next, Restart or
// Keep / Start fresh, and the build's log in the panel (Cancel and Leave are the action line's)
#include <sstream>
#include "ap_lobby_panel.h"
#include "ap_screens.h"

namespace ap {
namespace {
void say_stage(State& s, const char* stage, const char* next) {
    add(s, Row::Info, stage, "", 0);
    add(s, Row::Info, next, "", 0);
}
}

void panel_build(State& s, const ApView& v) {
    if (v.build_log.empty()) return;
    s.panel.log = true;
    pan(s, PanelLine::Heading, "Build log");
    std::istringstream in(v.build_log);
    for (std::string line; std::getline(in, line);) pan(s, PanelLine::Log, line);
}

void seed_rows(State& s, const ApView& v) {
    switch (v.stage) {
    case Stage::Fetching: say_stage(s, "Getting your patch file", "The seed is built from it next."); break;
    case Stage::Building: say_stage(s, "Building the seed", "This takes a few minutes: the log is at the right."); break;
    case Stage::Restart:
        say_stage(s, "The seed is built: restart to load it", "The game restarts and joins the room by itself.");
        add(s, Row::Button, "Restart now", "", SEED_RESTART);
        break;
    case Stage::Connecting: say_stage(s, v.room.empty() ? "Connecting to the room" : "Connected to the room", "The game joins once a save is loaded."); break;
    case Stage::Linking:
        say_stage(s, "This slot has been played before on this seed", "Keep the progress, or start fresh.");
        add(s, Row::Button, "Keep the progress", "", SEED_KEEP);
        add(s, Row::Button, "Start fresh", "", SEED_FRESH);
        break;
    case Stage::Failed: say_stage(s, "It did not work", "Leave and try again: the problem is at the right."); break;
    default: break;
    }
    if (s.st.mode != Mode::Server) return;   // (the lobby's screen draws its own panel)
    server_panel(s, v);
    if (!v.error.empty()) pan(s, PanelLine::Text, v.error, "", PanelLine::Bad);
    panel_build(s, v);
}

void seed_act(State&, const ApView&, int id, int) {
    switch (id) {
    case SEED_RESTART:
        if (const MenuHost* h = host(); h && h->restart) h->restart();
        break;
    case SEED_KEEP: link(true); break;
    case SEED_FRESH: link(false); break;
    default: break;
    }
}
}
