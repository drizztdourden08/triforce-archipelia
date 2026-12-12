// Archipelia: the on-screen tracker's layout, pure (no ImGui: tests/test_trk_ov_layout.py compiles it alone). Where the HUD's
// left and right are on the game's grid, where the minimap and the item box are, and how blocks of cells stack from the bottom left
#pragma once
#include <vector>

namespace ap::trk::ov {
struct Span { float x0 = 0, x1 = 0; };
/// The HUD's canvas across, in the window's pixels: Middle, the grid's (grid_x, grid_w); Screen edges the picture's
/// (pic_x, pic_w, pic_h; pic_w 0: no picture known), where the game stops the side moves at 12:5 and, on three screens, keeps the middle
Span hud_span(bool edges, float pic_x, float pic_w, float pic_h, float grid_x, float grid_w);

/// A box of the 3840 x 2160 canvas (units from the middle, y up)
struct Box { float x0 = 0, y0 = 0, x1 = 0, y1 = 0; };
struct Placed { float x = 0, y = 0; };   // a point (a block's: its top left, from the area's top left, y down)
/// The minimap's frame: the game's own, or where Custom puts it (host/hos_wide_ui.c hud_transform: x, y and scale in hundredths)
/// ex: how far Screen edges moves it right from the game's 1920 half (half_x - 1920 on a wider picture, else 0); half_x: the canvas's
/// half width in units (1920, more on a wider picture with Screen edges); the box is in units from the canvas's middle
Box minimap_box(bool custom, int x, int y, int scale, float ex = 0.0f, float half_x = 1920.0f);
/// The item box's frame, the same way, from the buttons' Custom place: the HUD layout's Pa_SelectItem_00, 380 x 492 at 0.85
/// about (1626, 822): the box itself, 246 across in its middle, and the button's key under it, down to the frame's foot
Box item_frame(bool custom, int x, int y, int scale, float ex = 0.0f, float half_x = 1920.0f);
/// Where the counters' first row goes: its right end at the item box's own right edge, its middle just under its key
Placed under_items(const Box& item_frame);

/// Where the clocks go: their right end a small gap left of the item box's left edge, their top at the box's top
Placed beside_items(const Box& item_frame);

/// A block's size in cells
struct Block { int cols = 1, rows = 1; };
struct Plan {
    float scale = 1;            // the cells and gaps' scale, 1 down to kMinScale
    std::vector<Placed> at;     // by block
    bool fits = true;           // false: even the smallest scale was too large (the blocks are placed anyway)
};
constexpr float kMinScale = 0.45f;
/// Blocks stack upward from the area's bottom, in order; a column that is full starts the next one to its right. The scale goes
/// down evenly (all the blocks together) until they fit area_w x area_h. cell and gap at scale 1; sep between blocks
Plan plan(const std::vector<Block>& blocks, float area_w, float area_h, float cell, float gap, float sep);
}
