// Archipelia: the Tracker's Map view (docs/archipelia/tracker.md, Map view; the map mockup is a layout reference only): the
// game's own world map (MapTexWorldAll_00) with, at the game's own label of each area (trk_map_pins.h), the area's name on
// the game's location name plate (MapLocationNameBgFill_00 and its outline) and its count under the filter. The area of the
// cursor's row is marked; the rows of every area are listed beside it (trk_draw_rows.cpp), and the map follows the cursor
#include <algorithm>
#include <string>
#include <vector>
#include "trk_icons.h"
#include "trk_map_pins.h"
#include "trk_page_state.h"

namespace ap::trk {
namespace {
struct Tally {
    int shown = 0, checked = 0, total = 0;   // rows under the filter; checked of all, as the headings count
};

std::string count_text(const Tally& t, Filter f) {
    if (f == Filter::All) return std::to_string(t.checked) + " / " + std::to_string(t.total);
    std::string word = filter_name(f);
    word[0] = (char)(word[0] - 'A' + 'a');
    return std::to_string(t.shown) + " " + word;
}

/// one label: the game's name plate, the area's name, its count under it; the chosen one outlined in the cursor's gold
void label(ui::Ctx& c, ImVec2 at, const char* name, const std::string& count, bool chosen) {
    const float np = ui::lu(c, 34 * ui::kType), cp = ui::lu(c, 30), pad = ui::lu(c, 30);
    const float w = std::max(ui::size_of(c.f.strong, np, name).x, ui::size_of(c.f.body, cp, count.c_str()).x) + 2 * pad;
    const float h = ui::lu(c, 104);
    const ImVec2 a(at.x - w * 0.5f, at.y - h * 0.5f), b(at.x + w * 0.5f, at.y + h * 0.5f);
    const ui::Art *fill = layout_art("MapLocationNameBgFill_00"), *edge = layout_art("MapLocationNameBgOutline_00");
    const ImU32 rim = chosen ? ui::alpha(ui::kGoldHi, 0.7f + 0.3f * c.pulse) : ui::kSoft;
    if (fill && edge) ui::image(c, fill, a, b, ui::rgba(24, 18, 10, 225)), ui::image(c, edge, a, b, rim);
    else ui::plate(c, a, b, chosen);
    ui::text_mid_centre(c, c.f.strong, np, at.x, at.y - h * 0.17f, chosen ? ui::kGoldHi : ui::kInk, name);
    ui::text_mid_centre(c, c.f.body, cp, at.x, at.y + h * 0.22f, ui::kSoft, count.c_str());
}
}

void draw_map(ui::Ctx& c, PState& s, float x0, float x1, float top, float bottom) {
    const float k = std::min((x1 - x0) / kWorldW, (bottom - top) / kWorldH);
    const ImVec2 size(kWorldW * k, kWorldH * k), a((x0 + x1 - size.x) * 0.5f, top), mid(a.x + size.x * 0.5f, a.y + size.y * 0.5f);
    if (const ui::Art* map = layout_art("MapTexWorldAll_00")) ui::image(c, map, a, a + size);
    else {   // (being read, or the owner's files have no world map: the box and its name only)
        ui::box(c, a, a + size);
        ui::text_mid_centre(c, c.f.body, ui::lu(c, 40), mid.x, mid.y, ui::kSoft, "The game's world map");
    }
    int n = 0;
    const MapPin* pins = map_pins(&n);
    std::vector<Tally> tally(n);
    for (const Section& sec : s.sections) {
        const int p = pin_of(sec.title);
        if (p < 0) continue;
        tally[p].shown += (int)sec.rows.size(), tally[p].checked += sec.checked, tally[p].total += sec.total;
    }
    int chosen = -1;
    if (s.sel >= 0 && s.sel < (int)s.lines.size() && s.lines[s.sel].section < (int)s.sections.size())
        chosen = pin_of(s.sections[s.lines[s.sel].section].title);
    // (the labels with rows under the filter, the chosen one last: on top of any it meets)
    for (int pass = 0; pass < 2; pass++)
        for (int p = 0; p < n; p++) {
            if ((p == chosen) != (pass == 1) || !tally[p].shown) continue;
            const ImVec2 at(mid.x + pins[p].x * k, mid.y - pins[p].y * k);
            label(c, at, pins[p].name, count_text(tally[p], s.filter), p == chosen);
        }
}
}
