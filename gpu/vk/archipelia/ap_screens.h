// Archipelia: what the page's screens share (the rows of a screen, the page's state). Internal to ap_page.cpp and ap_screen_*.cpp
#pragma once
#include <string>
#include <vector>
#include "ap_page.h"
#include "ap_service.h"
#include "ap_text.h"
namespace ap {
/// A row of the list at the left: a line of text, a button, a field typed into, a switch, or a value stepped with Left and Right
struct Row {
    enum Kind { Info, Button, Field, Toggle, Cycle } kind = Info;
    std::string label, value;
    bool on = false;   // (Toggle: its state)
    bool dim = false;  // (a button that does nothing now)
    int id = 0;        // (what it does: the screen's own number, see Id)
};
/// The rows' ids: the hundreds say which screen's they are
enum Id {
    OPT_MODE = 100, OPT_SERVER, OPT_SLOT, OPT_PASSWORD, OPT_LOBBY, OPT_PRESET, OPT_STRING, OPT_DEATHLINK, OPT_AUTO, OPT_PATCH, OPT_BUILD,
    OPT_CONNECT, OPT_FIND,
    JOIN_LOBBY = 200, JOIN_ADDRESS = 250, JOIN_GO, JOIN_BACK, JOIN_READY, JOIN_LEAVE,
    SEED_RESTART = 300, SEED_KEEP, SEED_FRESH, SEED_CANCEL, SEED_BACK,
    PLAY_PAUSE = 400, PLAY_DEATHLINK, PLAY_SAY, PLAY_SKIP, PLAY_DISCONNECT
};
struct State {
    std::vector<Row> rows;
    std::vector<ImVec4> rects;       // where each row was drawn (x0 y0 x1 y1, pixels; zero when off the screen): for the mouse
    std::vector<std::string> side;   // the pane at the right: console, hints, the build's log (oldest first)
    std::string side_title;
    int sel = 0;
    Edit edit;                       // the field being typed into (edit.on)
    Kbd kbd;
    ApSettings st;                   // what the service has saved, as edited here
    std::string join_text, skip_text;
    bool ready = false;              // (the Ready switch: the view does not say)
    int patch = 0, preset = 0;       // (the choices stepped through)
    bool loading = true;             // the service has not read settings.ini yet: no rows, nothing to edit or save
    std::string failed_note;         // (a line of our own: no patch chosen ...)
};
State& state();
const MenuHost* host();
void sound(int which);                                   // 0 move, 1 accept, 2 back
bool page_started();                                     // the service was started by the page
void begin_edit(State& s, int id, const std::string& now, bool secret);
void add(State& s, Row::Kind kind, const std::string& label, const std::string& value, int id, bool on = false, bool dim = false);
void save_settings(State& s);
void rows_for(State& s, const ApView& v);               // the rows of the screen the view's stage is on (ap_page.cpp)

/// Each screen: its rows (and the side pane) for the view; what a row does (dir: -1 Left, 0 confirm, 1 Right); what a typed text does
void options_rows(State& s, const ApView& v);
void options_act(State& s, const ApView& v, int id, int dir);
void options_done(State& s, const ApView& v);
void join_rows(State& s, const ApView& v);
void join_act(State& s, const ApView& v, int id, int dir);
void join_done(State& s, const ApView& v);
void seed_rows(State& s, const ApView& v);
void seed_act(State& s, const ApView& v, int id, int dir);
void play_rows(State& s, const ApView& v);
void play_act(State& s, const ApView& v, int id, int dir);
void play_done(State& s, const ApView& v);
}
