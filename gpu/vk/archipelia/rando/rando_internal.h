// Archipelia: what the Randomizer page's files share (its state, the lines of the right pane). Internal to rando_*.cpp
#pragma once
#include <atomic>
#include <string>
#include <vector>
#include "../ap_row_draw.h"
#include "../ap_screens.h"
#include "rando_view.h"
namespace ap::rando {
using namespace view;
/// What a line does when chosen
enum class Act { None, Preset, Copy, Import, Setting };
/// A line of the right pane: a section's header, or a row (a setting, a preset, a button)
struct Line {
    bool header = false;
    Row row;                  // (the header's text is row.label)
    Act act = Act::None;
    std::string id;           // the setting's, or the preset's
    std::string option;       // (in a Multi's sub-list: the option the switch is)
    std::string tip;
    Kind kind = Kind::Toggle; // (Act::Setting)
    bool held = false;
    bool pick() const { return !header && row.kind != Row::Info; }   // (the cursor can rest on it)
};
/// A sidebar entry: the Preset page (page -1) or one of the snapshot's pages
struct Entry { std::string heading, title; int page = -1; };
enum class Focus { Side, Settings, Sub };

struct RState {
    Snapshot snap;
    View* view = nullptr;
    std::vector<Entry> entries;
    int side = 0, side_first = 0;
    int side_hover = -1;                   // (the entry under the pointer: lit only; a left click chooses it, as Triforce's tabs)
    std::vector<Line> lines;
    int sel = 0, first = 0;
    bool follow = true;                    // (the lines keep the cursor in view; the wheel lets go of it until a key moves it)
    ImVec4 lines_rect{0, 0, 0, 0};         // (where the lines were drawn, pixels: the wheel over them scrolls them)
    Focus focus = Focus::Side;
    std::string sub;                       // (Focus::Sub: the Multi's id)
    std::vector<ImVec4> rects, side_rects; // (where each line / entry was drawn, pixels, zero off screen: for the mouse)
    Edit edit;                             // (the pasted string being typed: edit.on)
    Kbd kbd;
    bool back_taken = false;               // (the last tick used Back itself)
    std::atomic<bool> text{false};         // (a string is being typed: the host sends the typed characters)
    float help_scroll = 0, help_max = 0;   // (the help panel's scroll and how far it goes, layout units; the last drawing's max)
    std::string help_key;                  // (what the help was about when it last followed its highlighted entry: HelpFocus)
    ImVec4 help_rect{0, 0, 0, 0};          // (where the help panel was drawn, pixels: the wheel over it scrolls it)
};
RState& rstate();
void sound(int which);                    // (the host's: 0 move, 1 accept, 2 back)
/// What the chosen line does; dir: -1 Left, 0 Confirm, 1 Right. A Multi's Right or Confirm enters its sub-list (the focus changes)
void line_act(RState& s, int dir);
/// Whether Left and Right step the line (a switch, a choice, a number); the others Left leaves the settings on
bool steppable(const Line& l);
void begin_import(RState& s);             // (the string's field opens on the keyboard)
void done_import(RState& s);              // (the field's text is imported)

/// The sidebar's entries for the snapshot (Preset first, then each page; the Debug heading skipped)
void entries_build(RState& s);
/// The lines of the entry chosen (or of the Multi s.sub when Focus::Sub), from the snapshot
void lines_build(RState& s);
/// A number as "1.5x" (value / times, at most two decimals) or the plain integer
std::string number_text(int value, int times);
/// The text a setting's value shows ("1.5x", an option's label, "3 chosen")
std::string value_text(const Setting& st);
/// What the help panel is about (`key`: the line, its switch, its value) and how far (layout units) its lines scroll for the
/// highlighted entry (the current choice, the cursor's switch) to show whole: a new key scrolls the panel there
struct HelpFocus { std::string key; float follow = 0; };
/// The right panel for the line under the cursor: what the setting means and its choices, the current one marked (rando_help.cpp);
/// w, h: the panel's text width and height in pixels
Panel help_panel(ui::Ctx& c, const RState& s, float w, float h, HelpFocus* out);
/// The help panel's scroll from the input (rando_scroll.cpp): the right stick, the mouse wheel over the panel, Home and End
void help_scroll_tick(RState& s, const Input& in);
/// The lines' scroll (rando_scroll.cpp): the wheel over them; a key's move has them follow the cursor again
void lines_scroll_tick(RState& s, const Input& in);
/// The cursor's moves (rando_nav.cpp). next_pick: the next line it can rest on from `from` in dir, round (`from` when none)
int next_pick(const RState& s, int from, int dir);
/// The sidebar's entry `to` chosen: its lines, the cursor on the first, the focus on the sidebar
void set_side(RState& s, int to);
/// Up and Down: the next line; off the page's end onto the next page's (the sidebar follows), off the last page round to the first
void move_line(RState& s, int dir);
/// Previous and next section: to the next section's first line, or (back) to the top of this one, then the previous one's, across pages
void jump_section(RState& s, int dir);   // the previous (-1) or next sidebar page, at its first line; none past the ends
/// The page's warning of the entry chosen ("" none)
const std::string& warning_of(const RState& s);
/// The setting under a line (the snapshot's), or null
const Setting* setting_of(const RState& s, const std::string& id);
}
