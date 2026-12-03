// Archipelia: the mark of the picked value in a list of values (an option's Values, a setting's Choices): a check drawn as a vector,
// in a column every entry of the list keeps free at its left so the labels line up; only the picked entry draws it
#pragma once
#include "ap_layout.h"
namespace ap {
/// The column's width for text px tall: the check's size and the gap to the label
float pick_room(ui::Ctx& c, float px);
/// The check centred vertically on a line of text px tall whose top is at y, starting at x
void pick_mark(ui::Ctx& c, float x, float y, float px, ImU32 col);
}
