// Archipelia: the row both pages (Archipelia, Randomizer) draw, and the text-entry overlay they share
#pragma once
#include <string>
#include "ap_page.h"
#include "ap_status_draw.h"
#include "ap_text.h"
namespace ap {
/// A row of a list: a line of text, a button, a field typed into, a switch, or a value stepped with Left and Right; a Choice is a
/// tall card (label large, value a line of description under it, `on` when it is the one chosen); a Heading names the rows under it
/// (not selectable); a Fact is a read-only line in a plate, its label at the left and its value at the right (not selectable); a Step is a sub-step of the wizard step with its mark (a check, the spinner, dim, red) (not selectable); a Status reports a state
/// (not an explanation) as a tinted callout, its tone `say` (not selectable)
struct Row {
    enum Kind { Info, Button, Field, Toggle, Cycle, Choice, Heading, Fact, Step, Status } kind = Info;
    enum Mark { Waiting, Active, Done, Failed } mark = Waiting;   // (Step: where the sub-step is; value is the reason it failed)
    enum Place { List, Action } place = List;   // where the Archipelia page puts it (the Randomizer page keeps List)
    std::string label, value;
    bool on = false;   // (Toggle: its state)
    bool dim = false;  // (a button that does nothing now; a setting held at a value)
    bool danger = false;   // (an Action button that ends a session: drawn red)
    int id = 0;        // (what it does: the screen's own number)
    Say say = Say::Info;   // (Status: its tone)
};
/// A row the cursor can rest on: not a line of text, a heading, a fact, a sub-step or a status
inline bool row_selectable(const Row& r) { return r.kind != Row::Info && r.kind != Row::Heading && r.kind != Row::Fact && r.kind != Row::Step && r.kind != Row::Status; }
/// A row's height at this width: a Choice two lines, a Heading the Randomizer's header, an Info the lines its text wraps to
float row_height(ui::Ctx& c, const Row& r, float gap, float width);
/// One row over a..b (pixels); sel: the cursor is on it
void draw_row(ui::Ctx& c, const Row& r, ImVec2 a, ImVec2 b, bool sel);
/// A field being typed into: the on-screen keyboard (the host's), else a plate with the text
void draw_edit(ui::Ctx& c, const Edit& e, const Kbd& k);
}
