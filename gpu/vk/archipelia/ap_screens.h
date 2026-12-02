// Archipelia: what the page's screens share (the rows of a screen, the page's state). Internal to ap_page*.cpp and ap_screen_*.cpp
#pragma once
#include <string>
#include <vector>
#include "ap_page.h"
#include "ap_row_draw.h"
#include "ap_service.h"
#include "ap_steps.h"
#include "ap_text.h"
namespace ap {
/// The rows' ids: the hundreds say which screen's they are (1 Options, 2 Join lobby, 3 seed, 4 Playing, 5 lobby session,
/// 6 the action line, 7 server Connect); 2xx and 5xx are ap_lobby_ids.h's
enum Id {
    OPT_MODE = 100, OPT_RANDO, OPT_DEATHLINK, OPT_AUTO,
    SEED_RESTART = 300, SEED_KEEP, SEED_FRESH,
    PLAY_PAUSE = 400, PLAY_DEATHLINK, PLAY_SAY, PLAY_SKIP,
    ACT_NEXT = 600, ACT_BACK, ACT_JOIN, ACT_CONNECT, ACT_CANCEL, ACT_LEAVE, ACT_DISCONNECT,
    CON_SERVER = 700, CON_SLOT, CON_PASSWORD, CON_PATCH, CON_BUILD
};
struct State {
    std::vector<Row> rows;           // Top row(s), the screen's rows, then the Action rows
    std::vector<ImVec4> rects;       // where each row was drawn (x0 y0 x1 y1, pixels; zero when off the screen): for the mouse
    std::vector<ImVec4> step_rects;  // the stepper's lines, in step order
    std::vector<std::string> side;   // the pane at the right: console, hints, the build's log (oldest first)
    std::string side_title;
    int sel = 0, first = 0, shown_step = 0;   // first: the first List row drawn
    Edit edit;                       // the field being typed into (edit.on)
    Kbd kbd;
    ApSettings st;                   // what the service has saved, as edited here
    std::string join_text, skip_text;
    int patch = 0, preset = 0;       // (the choices stepped through)
    bool loading = true;             // the service has not read settings.ini yet: no rows, nothing to edit or save
    std::string failed_note;         // (a line of our own: no patch chosen ...)
    Pre pre_join = Pre::Options;     // the step shown while no session runs
    StepInfo info;                   // the step now
    bool back_taken = false;         // this tick's Back was used by the page: the menu must not leave
    bool prev_failed = false, browsing = false;
    std::string status;              // the action line's text; status_bad: drawn red
    bool status_bad = false;
};
State& state();
const MenuHost* host();
void sound(int which);                                   // 0 move, 1 accept, 2 back
bool page_started();                                     // the service was started by the page
void begin_edit(State& s, int id, const std::string& now, bool secret);
void add(State& s, Row::Kind kind, const std::string& label, const std::string& value, int id, bool on = false, bool dim = false);
void save_settings(State& s);
void rows_for(State& s, const ApView& v);               // the rows of the step the view is on (ap_page_rows.cpp)
void act(State& s, const ApView& v, int id, int dir);   // what a row does, by its hundreds
void done(State& s, const ApView& v);                   // what the typed text does, by the field's hundreds

/// The action line (ap_action.cpp): the rows at its right, its text, and Back
void action_rows(State& s, const ApView& v);
void action_act(State& s, const ApView& v, int id, int dir);
bool back_pressed(State& s, const ApView& v);           // Back (key or button): true when the page used it

/// Each screen: its rows (and the side pane) for the view, appended to s.rows; what a row does (dir: -1 Left, 0 confirm, 1 Right);
/// what a typed text does
void options_rows(State& s, const ApView& v);           // step 1
void options_act(State& s, const ApView& v, int id, int dir);
void connect_rows(State& s, const ApView& v);           // server step 2
void connect_act(State& s, const ApView& v, int id, int dir);
void connect_done(State& s, const ApView& v);
void side_build(State& s, const ApView& v);             // the build's log into the side pane
void seed_rows(State& s, const ApView& v);           // the seed's sub-stage rows (Restart, Linking) and the build log
void seed_act(State& s, const ApView& v, int id, int dir);
void play_rows(State& s, const ApView& v);
void play_act(State& s, const ApView& v, int id, int dir);
void play_done(State& s, const ApView& v);

/// The lobby's screens (ap_screen_join.cpp, ap_screen_lobby.cpp)
void join_rows(State& s, const ApView& v);                 // step 2, lobby
void join_act(State& s, const ApView& v, int id, int dir);
void join_done(State& s, const ApView& v);
bool join_ready(const State& s, const ApView& v, std::string& missing);   // Join lobby enabled; else one sentence
void join_go(State& s, const ApView& v);                    // the Join lobby action
void lobby_rows(State& s, const ApView& v, int step);       // steps 3-5 content
void lobby_act(State& s, const ApView& v, int id, int dir);
}
