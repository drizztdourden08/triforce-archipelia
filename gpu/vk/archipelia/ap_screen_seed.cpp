// Archipelia: the stages after the lobby's start (and the server's way in): the stage as a sentence, what happens next, Restart or
// Keep / Start fresh, and the build's log in the panel (Cancel and Leave are the action line's)
#include <sstream>
#include "ap_lobby_panel.h"
#include "ap_screens.h"

namespace ap {
namespace {
void say_stage(State& s, const char* stage, const char* next) {
    add(s, Row::Status, stage, "", 0), s.rows.back().say = Say::Warn;
    add(s, Row::Info, next, "", 0);
}

/// The seed's sub-steps (each with its mark), then one sentence on what happens next
void steps_then(State& s, const ApView& v, const char* next) {
    seed_steps(s, v, s.st.mode == Mode::Lobby);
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
    case Stage::Fetching:
        steps_then(s, v, "The patch holds your world's seed. It is built into a mod for the game next.");
        break;
    case Stage::Building:
        steps_then(s, v, "The game loads its mods only as it starts, so it has to restart when this is done. The build takes a few minutes: its log is at the right.");
        break;
    case Stage::Restart:
        steps_then(s, v, "Restart now saves and closes the game, then opens it again with the seed loaded. It reconnects to the room by itself, and then you play. Until you restart, the game runs without the seed.");
        add(s, Row::Button, "Restart now", "", SEED_RESTART);
        break;
    case Stage::Connecting:
        steps_then(s, v, "The seed is loaded. Load a save in the game: it joins the room once a save is loaded.");
        break;
    case Stage::Linking:
        say_stage(s, "This slot has been played before on this seed",
                  "Keep the progress continues from where it was. Start fresh begins again from nothing.");
        add(s, Row::Button, "Keep the progress", "", SEED_KEEP);
        add(s, Row::Button, "Start fresh", "", SEED_FRESH);
        break;
    case Stage::Failed: steps_then(s, v, "Leave and try again: the problem is at the right."); break;
    default: break;
    }
    if (s.st.mode != Mode::Server) return;   // (the lobby's screen draws its own panel)
    server_panel(s, v);
    if (!v.error.empty()) pan(s, PanelLine::Status, v.error, "", PanelLine::Bad);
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
