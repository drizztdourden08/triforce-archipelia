// Archipelia: the on-screen tracker's blocks, each drawn at a top left (see trk_ov.h). Internal to trk_ov_*.cpp
#pragma once
#include "trk_ov.h"
#include "trk_ov_cells.h"
#include "trk_types.h"

namespace ap::trk::ov {
/// What a block draws with: the window's context, the HUD's edged text, the digits' font, a cell's size and the gap between
struct Pen {
    ui::Ctx* c = nullptr;
    EdgedText edged = nullptr;
    ImFont* digits = nullptr;
    float cell = 0, gap = 0;
    float width(int cols) const { return cols * cell + (cols - 1) * gap; }
    float height(int rows) const { return rows * cell + (rows - 1) * gap; }
};
constexpr int kCountsCols = 8, kDungeonCols = 11, kDungeonRows = 5;   // (a block's cells: the check counts, the dungeons' table)

/// A text (digits or letters) with the HUD's soft dark edge, its middle at y, its left (or right) end at x
void edged_at(const Pen& p, ImFont* font, float px, float x, float y, bool right, ImU32 col, const char* text);
void draw_cell(const Pen& p, ImVec2 a, const Look& look);
void draw_group(const Pen& p, const Group& g, const Held& held, ImVec2 origin);
void draw_counts(const Pen& p, const Counts& n, ImVec2 origin);        // done, available, locked, total (the page's marks and colours)
void draw_dungeons(const Pen& p, const Held& held, ImVec2 origin);     // a table: a column a dungeon, rows map, compass, small keys, boss key
/// The pictures are read from the game's files one at a time after a start. These ask for a block's and say when it can be drawn whole
/// (a picture the files do not have counts as read)
bool ready(const char* name);
bool group_ready(const Group& g, const Held& held);
bool dungeons_ready();
}
