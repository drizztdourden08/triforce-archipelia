// Archipelia: the lobby list's empty state drawn (see ap_list_empty.h)
#include "ap_list_empty.h"
#include <algorithm>
#include <cstring>
#include <utility>
#include <vector>

namespace ap {
namespace {
using Cut = std::pair<const char*, const char*>;

/// t cut to lines of w pixels at most (a word wider than a line keeps a whole UTF-8 letter at least)
std::vector<Cut> lines_of(ImFont* font, float px, const char* t, float w) {
    std::vector<Cut> out;
    const char* end = t + strlen(t);
    while (t < end) {
        const char* cut = font->CalcWordWrapPosition(px, t, end, w);
        if (cut == t) {
            cut = t + 1;
            while (cut < end && ((unsigned char)*cut & 0xC0) == 0x80) cut++;
        }
        const char* e = cut;
        while (e > t && (e[-1] == ' ' || e[-1] == '\n')) e--;
        out.emplace_back(t, e);
        t = cut;
        while (t < end && (*t == ' ' || *t == '\n')) t++;
    }
    return out;
}
}  // namespace

void list_empty_draw(ui::Ctx& c, const ListEmpty& e, float x, float w, float top, float bottom) {
    const float tpx = ui::lu(c, 48 * ui::kType), px = ui::lu(c, 40 * ui::kType), gap = ui::lu(c, 22), lh = px * 1.3f;
    const char* title = ::mkwvk::i18n::tr(e.title.c_str());
    const std::vector<Cut> msg = lines_of(c.f.body, px, ::mkwvk::i18n::tr(e.text.c_str()), w);
    const float h = tpx + (msg.empty() ? 0 : gap + msg.size() * lh - px * 0.3f);
    float y = std::max(top, (top + bottom - h) * 0.5f);
    const float cx = x + w * 0.5f;
    c.d->PushClipRect(ImVec2(x, top), ImVec2(x + w, bottom), true);
    c.d->AddText(c.f.strong, tpx, ImVec2(cx - ui::size_of(c.f.strong, tpx, e.title.c_str()).x * 0.5f, y), ui::kGoldHi, title);
    y += tpx + gap;
    const ImU32 col = e.bad ? ui::rgba(255, 140, 120) : ui::kSoft;   // (the panel's Bad tone for a scan that failed)
    for (const Cut& l : msg) {
        const float lw = c.f.body->CalcTextSizeA(px, FLT_MAX, 0, l.first, l.second).x;
        c.d->AddText(c.f.body, px, ImVec2(cx - lw * 0.5f, y), col, l.first, l.second);
        y += lh;
    }
    c.d->PopClipRect();
}
}  // namespace ap
