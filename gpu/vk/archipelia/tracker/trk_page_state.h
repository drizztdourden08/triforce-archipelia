// Archipelia: what the Tracker page's files share (its state, the lines it lists, the places the pointer can hit). Internal
// to trk_page*.cpp and trk_draw*.cpp
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../ap_page.h"
#include "trk_buy.h"
#include "trk_page.h"
#include "trk_types.h"
#include "trk_wallet.h"

namespace ap::trk {
/// One line of the list: a section's heading, or a location (an index into the snapshot's locs)
struct Line {
    bool header = false;
    int section = 0;
    int loc = -1;
};

constexpr int kGroups = 2;            // Region, Sphere: what X cycles
enum class Layout { List, Cards };    // how the sections are shown (A switches; kept while the game runs)

constexpr int kOptRows = 18;   // trk_options.cpp: "Always shown", then the overlay's seventeen categories

struct PState {
    Filter filter = Filter::Available;
    Group group = Group::Region;
    Layout layout = Layout::List;
    Snapshot snap;                     // the store's, as last taken
    std::vector<Section> sections;
    std::vector<Line> lines;
    int sel = 0;                       // the cursor's line (never a heading while there is a row)
    int first = 0;                     // the first line shown (cards: the first row of the grid, a heading counting as one)
    int cols = 4;                      // cards in a grid row, as last drawn
    int units = 0;                     // what the cards scroll in (their rows, headings too), as last drawn
    bool follow = true;                // keep the cursor in view (off once the wheel scrolls)
    bool leave = false;
    int leave_to = 0;   // (the game's page that click was on)
    // (the pointer's places, pixels, as drawn: x0, y0, x1, y1)
    ImVec4 filter_rects[4] = {}, group_rects[kGroups] = {}, tab_rects[4] = {}, view_rects[2] = {};
    std::vector<ImVec4> line_rects;   // (by line; zero when not shown)
    ImVec4 list_rect = {};
    int shown = 0;                     // lines that fit the list, as last drawn
    int hover_filter = -1, hover_group = -1, hover_tab = -1, hover_view = -1;
    // (the options under the legend, trk_options.cpp: the cursor's row, -1 while they have none; the rows' places)
    int opt_cur = -1, opt_hover = -1;
    ImVec4 opt_rects[kOptRows] = {};
    bool back_taken = false;           // the last tick's Back went to the options' cursor, not out of the page
    // (buying a hint, trk_page_buy.cpp: the purchase, the room's points as last taken, and why the cursor's check cannot be bought)
    Buy buy;
    Wallet wallet;
    BuyWhy buy_why = BuyWhy::NoRoom;
    bool items = false;                // the items under the checks show: always, or the button held (trk_items_shown.h)
};

PState& pstate();
void rebuild(PState& s);              // the sections and lines again (the snapshot, the filter or the grouping changed)
bool row_line(const PState& s, int i);
inline bool inside(const ImVec4& r, float x, float y) { return r.z > r.x && x >= r.x && x < r.z && y >= r.y && y < r.w; }

bool options_tick(PState& s, const PageInput& p, bool& changed);          // trk_options.cpp: true while the options have the input
bool options_pointer(PState& s, float x, float y, bool click);            // the rows under the pointer; true when something changed
bool buy_tick(PState& s, const PageInput& p);                              // trk_page_buy.cpp: true when something changed
std::string buy_line(const PState& s);                                      // the note over the prompts (question, wait, refusal, reason); empty when none
float draw_buy_line(ui::Ctx& c, const PState& s, float x0, float x1, float bottom);   // trk_draw_buy.cpp: the note on a plate above `bottom`; the bottom for the list
float draw_options(ui::Ctx& c, PState& s, float x0, float x1, float top, float k);   // the headings and the rows; the y under them
constexpr int kGameTabs = 3;          // the panel's own pages before ours: Key Items, Threads of Time, Map
constexpr const char* kTabNames[kGameTabs + 1] = {"Key Items", "Threads of Time", "Map", "Tracker"};
void draw_tabs(ui::Ctx& c, PState& s, int sel = kGameTabs, float band_a = 1, float names_a = 1);   // trk_draw_tabs.cpp: sel the chosen page (the panel's own while the Tracker is shut); band_a the band's and plates' alpha, names_a the names' and L and R's (trk_panel.h PanelFade)
void draw_rows(ui::Ctx& c, PState& s, float x0, float x1, float bar0, float bar1, float top, float bottom);   // trk_draw_rows.cpp
/// what the list or the grid scrolls in: lines, or the cards' rows
inline int scroll_total(const PState& s) { return s.layout == Layout::Cards ? s.units : (int)s.lines.size(); }
void draw_cards(ui::Ctx& c, PState& s, float x0, float x1, float bar0, float bar1, float top, float bottom);   // trk_draw_cards.cpp
int card_step(const PState& s, int at, int dir);                        // trk_cards_nav.cpp: the card a grid row up (-1) or down (1) from at, or -1
void draw_heading(ui::Ctx& c, const Section& sec, float x0, float x1, float y, float h);   // trk_draw_rows.cpp: a section's heading
void picture(ui::Ctx& c, const Loc& l, ImVec2 a, ImVec2 b, bool dim, ImU32 ink);   // trk_picture.cpp: a card's big picture in the square a..b
float draw_view_toggle(ui::Ctx& c, PState& s, float right, float my);   // trk_draw_view.cpp: List | Cards; the x it begins at
void mark(ui::Ctx& c, Access a, ImVec2 m);                              // trk_legend.cpp: a row's status mark
float hint_mark(ui::Ctx& c, ImVec2 right_mid);                          // a hinted check's tag "Hint", its right end at right_mid; its width
ImU32 name_ink(Access a);                                               // its name's colour
float draw_legend(ui::Ctx& c, float x0, float x1, float top, float k);   // k: the left column's scale (1: the page's own); the y under it
}
