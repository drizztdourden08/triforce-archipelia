// Archipelia: the text a field of the page is typed into
#include "ap_text.h"

namespace ap {
namespace {
constexpr size_t kMax = 600;   // (a settings string is the longest thing typed here)
std::string field_shown;

bool pop(std::string& s) {   // (a whole UTF-8 character off the end)
    if (s.empty()) return false;
    size_t n = s.size() - 1;
    while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) n--;
    s.erase(n);
    return true;
}
}

bool edit_type(Edit& e, const std::string& chars) {
    bool changed = false;
    for (const char ch : chars) {
        const unsigned char u = (unsigned char)ch;
        if (u == 8) changed |= pop(e.text);
        else if (u == 127) changed |= !e.text.empty(), e.text.clear();
        else if (u >= 0x20 && e.text.size() < kMax) e.text += ch, changed = true;   // (a UTF-8 sequence's bytes arrive in order)
    }
    return changed;
}

bool edit_key(Edit& e, int key) {
    if (key == KEY_SPACE) return e.text.size() < kMax ? (e.text += ' ', true) : false;
    if (key == KEY_DELETE) return pop(e.text);
    if (key == KEY_CLEAR) return !e.text.empty() ? (e.text.clear(), true) : false;
    if (key > 0 && key < 0x80 && e.text.size() < kMax) return e.text += (char)key, true;
    return false;
}

std::string edit_shown(const Edit& e) {
    if (!e.secret) return e.text;
    std::string dots;
    for (const char ch : e.text)
        if (((unsigned char)ch & 0xC0) != 0x80) dots += '*';
    return dots;
}

void text_field_set(const std::string& shown) { field_shown = shown; }

void text_field_draw(ui::Ctx& c, ImVec2 a, ImVec2 b) {
    const float px = 20 * c.s, room = b.x - a.x - 12 * c.s;
    std::string t = field_shown + "|";
    while (t.size() > 1 && ui::size_of(c.f.body, px, t.c_str()).x > room) {   // (the end of the text, where it is typed)
        size_t cut = 1;
        while (cut < t.size() && ((unsigned char)t[cut] & 0xC0) == 0x80) cut++;
        t.erase(0, cut);
    }
    ui::text_mid(c, c.f.body, px, a.x, (a.y + b.y) * 0.5f, ui::kInk, t.c_str());
}
}
