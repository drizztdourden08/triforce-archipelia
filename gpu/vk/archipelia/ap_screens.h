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
/// 6 the action line, 7 server Connect, 8 Connection); 2xx and 5xx are ap_lobby_ids.h's
enum Id {
    OPT_RANDO = 100, OPT_DEATHLINK, OPT_AUTO,
    SEED_RESTART = 300, SEED_KEEP, SEED_FRESH,
    PLAY_PAUSE = 400, PLAY_DEATHLINK, PLAY_SAY, PLAY_SKIP,
    ACT_NEXT = 600, ACT_BACK, ACT_JOIN, ACT_CONNECT, ACT_CANCEL, ACT_LEAVE, ACT_DISCONNECT,
    CON_SERVER = 700, CON_SLOT, CON_PASSWORD, CON_PATCH, CON_BUILD,
    CONN_LOBBY = 800, CONN_SERVER, CONN_REJOIN
};
/// One line of the detail panel at the right (tab-design.md 5.3)
struct PanelLine {
    enum Kind { Heading, Section, Fact, Text, Item, Log, Status, Option } kind = Text;
    std::string label, value;   // Fact: "Server" / "localhost:38290"; Item: a list entry, label left, value right;
                                // Option: its name at the left, its value at the right, `note` (its definition) under both across the width;
                                // Heading, Section (a smaller caption under a heading), Text (wrapped paragraph), Log (one console line, newest last): label only;
                                // Status: a line that reports a state, in a tinted callout (tone: Normal info, Good, Wait warn, Bad)
    std::string note;           // Option: the definition under it ("" none)
    enum Tone { Normal, Good, Wait, Bad } tone = Normal;   // the value's (Item, Fact, Option) or the text's colour, or the callout's
    enum Pick { NoPick, Unpicked, Picked } pick = NoPick;   // Item: an entry of a list of values keeps the check's column at its left; Picked draws it
};
struct Panel {
    std::string title;               // drawn large at the panel's top; empty: no panel title
    std::vector<PanelLine> lines;
    bool log = false;                // the lines are a console: the newest kept in view (the oldest scroll off the top)
    float scroll = 0;                // layout units scrolled from the top (smooth; panel_draw clamps it and clips the partial lines)
};
/// One lobby of the Join step's list at the right
struct ListEmpty { std::string title, text; bool bad = false; };   // the lobby list's empty state: a title, one message (bad: a failed scan)
struct LobbyItem {
    std::string name, free;       // free: "2/4 free"
    bool joinable = true, picked = false;
};
struct State {
    std::vector<Row> rows;           // the screen's rows (List), then the Action rows
    std::vector<ImVec4> rects;       // where each row was drawn (x0 y0 x1 y1, pixels; zero when off the screen): for the mouse
    std::vector<ImVec4> step_rects;  // the stepper's lines, in step order
    int step_hover = 0;              // the step under the pointer (1 to 3, 0 none): lit only; a left click chooses it
    Panel panel;                     // the detail panel at the right: the lobby, the room, the console, the build's log
    int sel = 0, first = 0, shown_step = 0;   // first: the first List row drawn
    Edit edit;                       // the field being typed into (edit.on)
    Kbd kbd;
    ApSettings st;                   // what the service has saved, as edited here
    std::string join_text, skip_text;
    int patch = 0, preset = 0;       // (the choices stepped through)
    bool loading = true;             // the service has not read settings.ini yet: no rows, nothing to edit or save
    std::string failed_note;         // (a line of our own: no patch chosen ...)
    Pre pre_join = Pre::Connection;  // the step shown while no session runs
    StepInfo info;                   // the step now
    bool back_taken = false;         // this tick's Back was used by the page: the menu must not leave
    bool prev_failed = false, browsing = false;
    std::string status;              // the action line's text; status_bad: drawn red
    bool status_bad = false;
    // The Join step's lobby list (Auto detection): a box at the left under the rows. list_cur -1 is the Refresh icon; list_empty says
    // once why the list is empty (ap_list_empty.h)
    std::vector<LobbyItem> lobbies;
    ListEmpty list_empty;
    bool list_on = false, list_focus = false, scanning = false;
    int list_cur = 0, list_first = 0;
    std::vector<ImVec4> list_rects;  // each lobby's place (pixels), and the Refresh icon's
    ImVec4 refresh_rect, list_box;
    // The detail panel's scroll (layout units), the row it is for, and what the last draw found: the furthest it goes; where the
    // panel and the rows' box were drawn (pixels: the wheel scrolls the one under the pointer); follow: the rows keep the cursor in
    // view (the wheel lets go of it until a key moves it, as Triforce's own rows)
    float view_scroll = 0, panel_max = 0;
    ImVec4 panel_box{0, 0, 0, 0}, content_box{0, 0, 0, 0};
    bool follow = true;
    int scroll_sel = -1;
    // The Connection step's radio group: Rejoin (when a seed is offline), the lobby, the server. Chosen by Confirm or a click only;
    // Next acts on it. Untouched, Rejoin is the default when it can be done
    bool conn_touched = false, rejoin_pick = false;
    // The seed's way (ap_substeps.cpp): the last sub-step reached, so a failure is shown at the one that failed
    int last_seed_step = 0;
};
State& state();
const MenuHost* host();
void sound(int which);                                   // 0 move, 1 accept, 2 back
bool page_started();                                     // the service was started by the page
void begin_edit(State& s, int id, const std::string& now, bool secret);
void step_add(State& s, Row::Mark mark, const std::string& label, const std::string& reason = "");   // a sub-step row (ap_substeps.cpp)
void lobby_wait_steps(State& s, const ApView& v);        // Joining / Waiting: joined, worlds checked, host approval
void seed_steps(State& s, const ApView& v, bool lobby);  // Ready to Connecting: patch, build, restart, room
void server_connect_steps(State& s, const ApView& v);    // the server's attempt in flight
void add(State& s, Row::Kind kind, const std::string& label, const std::string& value, int id, bool on = false, bool dim = false);
void pan(State& s, PanelLine::Kind kind, const std::string& label, const std::string& value = "",
         PanelLine::Tone tone = PanelLine::Normal, const std::string& note = "");   // a line appended to s.panel
void pan_to(std::vector<PanelLine>& to, PanelLine::Kind kind, const std::string& label, const std::string& value = "",
            PanelLine::Tone tone = PanelLine::Normal, const std::string& note = "");   // the same, appended to any list of lines
void save_settings(State& s);
void rows_for(State& s, const ApView& v);               // the rows of the step the view is on (ap_page_rows.cpp)
void act(State& s, const ApView& v, int id, int dir);   // what a row does, by its hundreds
bool list_tick(State& s, const ApView& v, const Input& in);   // the lobby list's input (ap_list_input.cpp): true when it took the tick
void panel_scroll(State& s, const Input& in);          // the detail panel's wheel over it, right stick, Home and End (ap_panel_scroll.cpp)
void content_scroll(State& s, const Input& in);        // the rows' box: the wheel over it scrolls the rows, a key move brings the cursor back (ap_panel_scroll.cpp)
/// The page's sections are the steps before a session: previous and next are the action line's Back and Next (ap_action.cpp)
bool section_open(const State& s, int dir);            // the step has the button for dir (-1 Back, 1 Next): the prompt shows it
bool section_step(State& s, const ApView& v, const Input& in);   // PgUp / PgDn or a trigger pressed it: true when it took the tick
void done(State& s, const ApView& v);                   // what the typed text does, by the field's hundreds

/// The action line (ap_action.cpp): the rows at its right, its text, and Back
void action_rows(State& s, const ApView& v);
void action_act(State& s, const ApView& v, int id, int dir);
bool back_pressed(State& s, const ApView& v);           // Back (key or button): true when the page used it

/// Each screen: its rows (and the panel) for the view, appended to s.rows; what a row does (dir: -1 Left, 0 confirm, 1 Right);
/// what a typed text does
void connection_rows(State& s, const ApView& v);        // step 1: Archipelia lobby or Archipelago server (ap_screen_mode.cpp)
void connection_act(State& s, const ApView& v, int id, int dir);
bool rejoin_chosen(const State& s, const ApView& v);   // the Connection step's Rejoin radio is the one chosen (so Next rejoins)
void options_rows(State& s, const ApView& v);           // step 2
void options_act(State& s, const ApView& v, int id, int dir);
void connect_rows(State& s, const ApView& v);           // server step 3
void connect_act(State& s, const ApView& v, int id, int dir);
void connect_done(State& s, const ApView& v);
void panel_build(State& s, const ApView& v);            // the build's log into the panel (a console)
void seed_rows(State& s, const ApView& v);           // the seed's sub-stage rows (Restart, Linking) and the build log
void seed_act(State& s, const ApView& v, int id, int dir);
void play_rows(State& s, const ApView& v);
void play_act(State& s, const ApView& v, int id, int dir);
void play_done(State& s, const ApView& v);

/// The lobby's screens (ap_screen_join.cpp, ap_screen_lobby.cpp)
void join_rows(State& s, const ApView& v);                 // step 3, lobby
void join_act(State& s, const ApView& v, int id, int dir);
void join_done(State& s, const ApView& v);
bool join_ready(const State& s, const ApView& v, std::string& missing);   // Join lobby enabled; else one sentence
void join_go(State& s, const ApView& v);                    // the Join lobby action
void lobby_rows(State& s, const ApView& v, int step);       // steps 4-6 content
void lobby_act(State& s, const ApView& v, int id, int dir);
}
