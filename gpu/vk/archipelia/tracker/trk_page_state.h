// Archipelia: what the Tracker page's files share (its state, the lines it lists, the places the pointer can hit). Internal
// to trk_page*.cpp and trk_draw*.cpp
#pragma once
#include <cstdint>
#include <vector>
#include "../ap_page.h"
#include "trk_types.h"

namespace ap::trk {
/// One line of the list: a section's heading, or a location (an index into the snapshot's locs)
struct Line {
    bool header = false;
    int section = 0;
    int loc = -1;
};

constexpr int kGroups = 2;            // Region, Sphere: what X cycles

struct PState {
    Filter filter = Filter::Available;
    Group group = Group::Region;
    Snapshot snap;                     // the store's, as last taken
    std::vector<Section> sections;
    std::vector<Line> lines;
    int sel = 0;                       // the cursor's line (never a heading while there is a row)
    int first = 0;                     // the first line shown
    bool follow = true;                // keep the cursor in view (off once the wheel scrolls)
    bool leave = false;
    // (the pointer's places, pixels, as drawn: x0, y0, x1, y1)
    ImVec4 filter_rects[4] = {}, group_rects[kGroups] = {}, tab_rects[4] = {};
    std::vector<ImVec4> line_rects;   // (by line; zero when not shown)
    ImVec4 list_rect = {};
    int shown = 0;                     // lines that fit the list, as last drawn
    int hover_filter = -1, hover_group = -1, hover_tab = -1;
};

PState& pstate();
void rebuild(PState& s);              // the sections and lines again (the snapshot, the filter or the grouping changed)
bool row_line(const PState& s, int i);
inline bool inside(const ImVec4& r, float x, float y) { return r.z > r.x && x >= r.x && x < r.z && y >= r.y && y < r.w; }

constexpr int kGameTabs = 3;          // the panel's own pages before ours: Key Items, Threads of Time, Map
constexpr const char* kTabNames[kGameTabs + 1] = {"Key Items", "Threads of Time", "Map", "Tracker"};
void draw_tabs(ui::Ctx& c, PState& s);                                  // trk_draw_tabs.cpp
void draw_rows(ui::Ctx& c, PState& s, float x0, float x1, float bar0, float bar1, float top, float bottom);   // trk_draw_rows.cpp
void mark(ui::Ctx& c, Access a, ImVec2 m);                              // trk_legend.cpp: a row's status mark
ImU32 name_ink(Access a);                                               // its name's colour
void draw_legend(ui::Ctx& c, float x0, float x1, float top);
}
