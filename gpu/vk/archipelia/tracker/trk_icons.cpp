// Archipelia: the game's own icons on the Tracker's rows (see trk_icons.h)
#include "trk_icons.h"
#include <algorithm>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <thread>
#include "imgui_internal.h"   // (RegisterUserTexture)
#include "../../vk_game_tex.h"
#include "../ap_log.h"
#include "trk_icon_names.h"

namespace ap::trk {
namespace game_tex = ::mkwvk::game_tex;
namespace {
// (a row draws an icon about 60 px high: a 128 px copy is plenty, 64 KB, a sixteenth of 512's memory. A card draws it
// 212 layout units wide: 106 px at 1080p, 141 at 1440p, 212 at 4K, so its copy is 256 px: sharp at
// each, 256 KB; the ones seen on screen only are read, a few dozen at most, so about 8 to 16 MB, never the
// whole folder's 129. A picture is read at each size asked, so one used both ways is held twice)
const char* const kFolder = "UI/Tex/Icon";

enum class State { Asked, Read, Made, None };
struct Slot {
    State state = State::Asked;
    game_tex::Image img;     // (Read: the pixels, until made)
    mkwvk::ui::Art art;      // (Made)
};
std::mutex mu;
std::condition_variable cv;
std::map<std::string, Slot> slots;   // (a map: a slot's address stays while others are added)
std::deque<std::string> asked;
bool running = false;

/// a box filter down to max_side on the longer side, by halves (the icons are square powers of two; others keep their shape)
game_tex::Image shrink(game_tex::Image in, uint32_t max_side) {
    uint32_t f = 1;
    while (std::max(in.w, in.h) / f > max_side && in.w / (f * 2) && in.h / (f * 2)) f *= 2;
    if (f == 1) return in;
    game_tex::Image out;
    out.w = in.w / f, out.h = in.h / f, out.mask = in.mask, out.srgb = in.srgb;
    out.rgba.resize((size_t)out.w * out.h * 4);
    for (uint32_t y = 0; y < out.h; y++)
        for (uint32_t x = 0; x < out.w; x++)
            for (int ch = 0; ch < 4; ch++) {
                uint32_t sum = 0;
                for (uint32_t dy = 0; dy < f; dy++)
                    for (uint32_t dx = 0; dx < f; dx++) sum += in.rgba[((size_t)(y * f + dy) * in.w + x * f + dx) * 4 + ch];
                out.rgba[((size_t)y * out.w + x) * 4 + ch] = (unsigned char)(sum / (f * f));
            }
    return out;
}

/// the file's first texture (an icon file holds the one picture), or false
bool read_icon(const std::string& name, uint32_t max_side, game_tex::Image& out) {
    const std::string file = name + ".bntx.zs";
    bool ok = false;
    mkwvk::ui::game_files(kFolder, file.c_str(), [&](const std::string& found, const std::vector<unsigned char>& bytes) {
        if (ok || found != file) return;   // (the ending matched a longer name)
        game_tex::Bntx bntx;
        ok = bntx.parse(std::vector<unsigned char>(bytes)) && !bntx.entries.empty() && bntx.decode(bntx.entries[0], out);
    });
    if (ok) out = shrink(std::move(out), max_side);
    return ok;
}

void reader() {
    std::unique_lock<std::mutex> lk(mu);
    for (;;) {
        cv.wait(lk, [] { return !asked.empty(); });
        const std::string key = asked.back();   // (the newest first: the rows on screen now, not those scrolled past)
        asked.pop_back();
        lk.unlock();
        const size_t at = key.rfind('@');   // (the key: name@side)
        const std::string name = key.substr(0, at);
        game_tex::Image img;
        const bool ok = read_icon(name, (uint32_t)std::atoi(key.c_str() + at + 1), img);
        if (!ok) log("the Tracker's picture " + name + " could not be read from the game's files");
        lk.lock();
        Slot& s = slots[key];
        s.state = ok ? State::Read : State::None, s.img = std::move(img);
    }
}

void make(Slot& s) {   // (the menu's thread, in its frame: as ap_grey.cpp makes its copies)
    ImTextureData* t = IM_NEW(ImTextureData)();
    t->Create(ImTextureFormat_RGBA32, (int)s.img.w, (int)s.img.h);
    memcpy(t->GetPixels(), s.img.rgba.data(), s.img.rgba.size());
    t->UseColors = true;
    ImGui::RegisterUserTexture(t);
    s.art = mkwvk::ui::Art{t, (float)s.img.w, (float)s.img.h, s.img.mask};
    s.img = game_tex::Image{}, s.state = State::Made;
}

const mkwvk::ui::Art* get(const std::string& key) {
    std::lock_guard<std::mutex> lk(mu);
    const auto it = slots.find(key);
    if (it == slots.end()) {
        slots[key];
        asked.push_back(key);
        if (!running) running = true, std::thread(reader).detach();
        cv.notify_one();
        return nullptr;
    }
    Slot& s = it->second;
    if (s.state == State::Read) make(s);
    return s.state == State::Made ? &s.art : nullptr;
}
}

namespace {
std::string key_of(const char* name, int max_side) { return std::string(name) + "@" + std::to_string(max_side); }

/// the menu's name of a picture it loads itself ("menu:" cut off), or nullptr for a file of the icons' folder
const char* menu_picture(const char* name) {
    const size_t n = sizeof kMenuPicture - 1;
    return name && !std::strncmp(name, kMenuPicture, n) ? name + n : nullptr;
}
}

const mkwvk::ui::Art* icon(const char* name, int max_side) {
    if (const char* own = menu_picture(name)) return mkwvk::ui::art(own);   // (the menu loaded it whole, whatever the side)
    return name ? get(key_of(name, max_side)) : nullptr;
}

bool icon_gone(const char* name, int max_side) {
    if (const char* own = menu_picture(name)) return !mkwvk::ui::art(own);
    std::lock_guard<std::mutex> lk(mu);
    const auto it = slots.find(key_of(name, max_side));
    return it != slots.end() && it->second.state == State::None;
}

void draw_icon(mkwvk::ui::Ctx& c, const mkwvk::ui::Art* t, ImVec2 a, ImVec2 b, bool dim) {
    const float k = std::min((b.x - a.x) / t->w, (b.y - a.y) / t->h), w = t->w * k * 0.5f, h = t->h * k * 0.5f;
    const ImVec2 m((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
    mkwvk::ui::image(c, t, ImVec2(m.x - w, m.y - h), ImVec2(m.x + w, m.y + h), mkwvk::ui::alpha(IM_COL32_WHITE, dim ? 0.45f : 1.0f));
}
void draw_silhouette(mkwvk::ui::Ctx& c, const mkwvk::ui::Art* t, ImVec2 a, ImVec2 b) {
    // (the picture's shape alone: a black vertex colour keeps the texture's alpha, one dark half-clear tone, with a faint light edge)
    const float k = std::min((b.x - a.x) / t->w, (b.y - a.y) / t->h), w = t->w * k * 0.5f, h = t->h * k * 0.5f;
    const ImVec2 m((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
    const float e = std::max(1.0f, (b.x - a.x) * 0.03f);
    const ImVec2 off[4] = {{-e, 0}, {e, 0}, {0, -e}, {0, e}};
    for (const ImVec2& o : off)
        mkwvk::ui::image(c, t, ImVec2(m.x - w + o.x, m.y - h + o.y), ImVec2(m.x + w + o.x, m.y + h + o.y), IM_COL32(255, 255, 255, 34));
    mkwvk::ui::image(c, t, ImVec2(m.x - w, m.y - h), ImVec2(m.x + w, m.y + h), IM_COL32(0, 0, 0, 150));
}
}
