// Archipelia: which step the page shows (the table of docs/archipelia/tab-design.md 4.1)
#include "ap_steps.h"

namespace ap {
namespace {
StepInfo in_step(int step, int failed = 0) {
    StepInfo r;
    r.step = step, r.in_session = true, r.failed = failed;
    return r;
}

StepInfo lobby_step(const ApView& v, StepInfo before) {
    switch (v.stage) {
    case Stage::Joining: case Stage::Waiting: return in_step(4);
    case Stage::Ready: case Stage::Fetching: case Stage::Building: case Stage::Restart: case Stage::Connecting: return in_step(5);
    case Stage::Linking: case Stage::Playing: return in_step(6);
    case Stage::Failed: if (v.in_lobby) return in_step(5, 5); break;   // (the build failed or the room refused: the session stays)
    case Stage::Options: if (v.in_lobby) return in_step(4); break;
    default: break;
    }
    if (v.join_failed) before.failed = 3;
    return before;
}

StepInfo server_step(const ApView& v, StepInfo before) {
    switch (v.stage) {
    case Stage::Connecting: return in_step(v.room.empty() ? 3 : 4);   // (the slot accepted: the room is joined, the game follows)
    case Stage::Fetching: case Stage::Building: case Stage::Restart: return in_step(4);
    case Stage::Linking: case Stage::Playing: return in_step(5);
    case Stage::Failed: before.step = 3, before.failed = 3; break;
    default: break;
    }
    return before;
}
}

StepInfo step_of(Mode mode, const ApView& v, Pre pre_join) {
    StepInfo r;
    r.step = (int)pre_join;
    return mode == Mode::Lobby ? lobby_step(v, r) : server_step(v, r);
}

int step_count(Mode mode) { return mode == Mode::Lobby ? 6 : 5; }

const char* step_label(Mode mode, int step) {
    static const char* const lobby[] = {"Connection", "Options", "Join lobby", "Host approval", "Ready", "Playing"};
    static const char* const server[] = {"Connection", "Options", "Connect", "Ready", "Playing"};
    if (step < 1 || step > step_count(mode)) return "";
    return mode == Mode::Lobby ? lobby[step - 1] : server[step - 1];
}

const char* step_title(Mode mode, int step) {
    static const char* const lobby[] = {"Connection", "Options", "Join a lobby", "Waiting for the host", "Getting ready", "Playing"};
    static const char* const server[] = {"Connection", "Options", "Connect to a server", "Getting ready", "Playing"};
    if (step < 1 || step > step_count(mode)) return "";
    return mode == Mode::Lobby ? lobby[step - 1] : server[step - 1];
}
}
