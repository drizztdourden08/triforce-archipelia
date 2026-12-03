// Archipelia: where the parts of our two pages sit: ONE set of bounds, shared by the pages' drawing and the menu's dark backdrop
#pragma once
#include "../vk_ui.h"
namespace ap {
namespace ui = ::mkwvk::ui;   // (as ap_page.h: the Triforce UI is mkwvk::ui)
/// ONE set of spacings (layout units, ui::lu) for every text block of our two pages: a box's inner padding, the gap between a
/// title and its body, between paragraphs, between cards, and around a heading. Triforce's own panels use 50 units at the sides
/// (vk_menu.cpp panels), so a box here pads 50 at its sides
namespace space {
inline constexpr float kBoxSide = 50, kBoxTop = 40, kBoxBottom = 36;    // a box's inner padding (the panel, the tip, the warning)
inline constexpr float kCardSide = 40, kCardTop = 30, kCardBottom = 30; // a plated card's inner padding (a choice, an item)
inline constexpr float kTitleGap = 16;     // a title (a card's name, the panel's title) to the text under it
inline constexpr float kParaGap = 22;      // paragraph to paragraph
inline constexpr float kCardGap = 28;      // card to card (the plate's soft rim is 28 units outside it)
inline constexpr float kFactGap = 12;      // fact to fact
inline constexpr float kHeadAbove = 30, kHeadBelow = 16;   // a heading's air above and below it
inline constexpr float kRowPad = 50;       // a row's inner side padding (its label, its radio mark)
inline constexpr float kMarkGap = 28;      // a radio mark to its label
inline constexpr float kSaveTagH = 46, kSaveTagGap = 6, kSaveTagSide = 40, kSaveTagText = 32;   // the save list's room plate under a card (its height, its gap to the card, its side inset, its text)
inline constexpr float kRim = 28;          // a plate's soft rim, which the next thing keeps clear of
}
/// Pixels. The backdrop is the dark column; everything else lies inside it, padded on both sides
struct Bounds {
    float back0, back1;   // the backdrop's columns (its soft edges are inside these, not drawn on)
    float side0, side1;   // the stepper (the Randomizer's sidebar)
    float pane0, pane1;   // the Randomizer's pane: its rows, the warning and the tip
    float bar0, bar1;     // the Randomizer's scroll bar strip, at the pane's right
    float cont0, cont1;   // the Archipelia page's content column (the step's rows)
    float panel0, panel1; // its panel at the right (about 40 % of what is right of the stepper)
    float act0, act1;     // its action line's strip, under both boxes
};
/// Of the window: the same at every output size, with the menu's sides wide or not (the Ctx is the menu's column)
Bounds page_bounds(const ui::Ctx& c);
/// The dark column behind either page (pixels): the page's content is laid out inside it
void page_backdrop(const ui::Ctx& c, float* x0, float* x1);
}
