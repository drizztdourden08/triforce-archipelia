// Archipelia: the lobby session (steps 4 to 6): the stage as a sentence and what happens next, then the stage's buttons; the panel
// is the lobby's (ap_lobby_panel.cpp), the build's log, or at Playing the hints and the console
#include "ap_lobby_ids.h"
#include "ap_lobby_panel.h"
#include "ap_screens.h"

namespace ap {
namespace {
void say_stage(State& s, const char* stage, const char* next) {
    add(s, Row::Info, stage, "", 0);
    add(s, Row::Info, next, "", 0);
}

/// The stage's rows: Joining, Waiting and Ready are the lobby's own; the later stages are the seed's and Playing's rows
void stage_rows(State& s, const ApView& v) {
    switch (v.stage) {
    case Stage::Joining: say_stage(s, "Joining the lobby", "The host's server answers in a moment."); break;
    case Stage::Waiting:
        if (v.approval_needed) say_stage(s, "Waiting for the host to approve you", "This screen moves on by itself once the host does.");
        else say_stage(s, "The host is checking the world", "You are ready as soon as every world is accepted.");
        break;
    case Stage::Ready:
        say_stage(s, "You are ready: waiting for the host to start",
                  "Nothing to do now. When the host starts, your seed is built into a mod and the game restarts to load it. It then reconnects to the room by itself.");
        break;
    case Stage::Playing: play_rows(s, v); break;
    default: seed_rows(s, v); break;
    }
}
}

void lobby_rows(State& s, const ApView& v, int) {
    stage_rows(s, v);
    lobby_panel(s, v);
    if (v.stage == Stage::Playing) panel_play(s, v);
    else panel_build(s, v);
}

void lobby_act(State&, const ApView&, int, int) {}
}
