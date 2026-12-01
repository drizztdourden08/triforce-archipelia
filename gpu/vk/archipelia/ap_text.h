// Archipelia: the text a field of the page is typed into (typed characters, the keyboard's keys, drawing)
#pragma once
#include <string>
#include "ap_page.h"
namespace ap {
struct Edit { bool on = false; int id = 0; bool secret = false; std::string text; };
/// Typed or pasted characters (UTF-8; 8 is Backspace, 127 clears): true when the text changed
bool edit_type(Edit& e, const std::string& chars);
/// One key of the on-screen keyboard (a character or a KEY_* value except KEY_ACTION): true when the text changed
bool edit_key(Edit& e, int key);
/// The text as it shows (a secret one as dots)
std::string edit_shown(const Edit& e);
/// The text the host's keyboard shows in its field (set by the page before it draws the keyboard), and its drawing
void text_field_set(const std::string& shown);
void text_field_draw(ui::Ctx& c, ImVec2 a, ImVec2 b);
}
