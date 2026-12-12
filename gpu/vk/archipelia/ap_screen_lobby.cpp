// Archipelia: the lobby session (steps 4 to 6): the stage as a sentence and what happens next, then the stage's buttons; the panel
// is the lobby's (ap_lobby_panel.cpp), the build's log, or at Playing the hints and the console
#include "ap_lobby_ids.h"
#include "ap_lobby_panel.h"
#include "ap_screens.h"

namespace ap {
namespace {
/// The room the game was in is stopped: the seat is kept, and the game joins by itself when the host resumes it (I-73)
void stopped_rows(State& s, const ApView& v) {
    const bool away = v.lobby_room.reconnecting;
    step_add(s, away ? Row::Active : Row::Done, away ? "Reaching Archipelia again" : "Joined the lobby");
    step_add(s, away ? Row::Waiting : Row::Active, "The host resumes the room");
    add(s, Row::Info, v.status, "", 0);
}

/// The stage's rows: Joining, Waiting and Ready are the lobby's own; the later stages are the seed's and Playing's rows
void stage_rows(State& s, const ApView& v) {
    if (v.lobby_room.reconnecting && !v.lobby_room.stopped)   // (Archipelia was closed or the network is down: tried again by itself)
        add(s, Row::Status, "Archipelia cannot be reached. Trying again.", "", 0), s.rows.back().say = Say::Warn;
    switch (v.stage) {
    case Stage::Joining:
    case Stage::Waiting:
        if (v.lobby_room.stopped) { stopped_rows(s, v); break; }
        lobby_wait_steps(s, v);
        add(s, Row::Info, v.approval_needed ? "This screen moves on by itself once the host approves you." : "You are ready as soon as every world is accepted.", "", 0);
        break;
    case Stage::Ready:
        seed_steps(s, v, true);
        add(s, Row::Info, "Nothing to do now. When the host starts, your seed is built into a mod and the game restarts to load it. It then reconnects to the room by itself.", "", 0);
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
