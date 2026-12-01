// Archipelia: the text clipboard (Windows; elsewhere it does nothing and says so)
#pragma once
#include <string>
namespace ap::rando {
bool clipboard_set(const std::string& utf8);   // true when the text is on the clipboard
}
