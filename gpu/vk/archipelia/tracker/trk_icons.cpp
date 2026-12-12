// Archipelia: the game's own icons on the Tracker's rows, and its world map's pictures (see trk_icons.h)
#include "trk_icons.h"
#include <algorithm>
#include <condition_variable>
#include <deque>
#include <map>
#include <mutex>
#include <thread>
#include "imgui_internal.h"   // (RegisterUserTexture)
#include "../../vk_game_tex.h"
#include "../ap_log.h"

namespace ap::trk {
namespace game_tex = ::mkwvk::game_tex;
namespace {
constexpr uint32_t kMaxSide = 128;   // (a row draws an icon about 60 px high: a 128 px copy is plenty, a sixteenth of 512's memory)
const char* const kFolder = "UI/Tex/Icon";
// (the layouts' textures: the world map, 4608 x 3360, halved: the page draws it about 1100 px wide; 15 MB, not 62)
constexpr uint32_t kLayoutMaxSide = 2400;
const char* const kLayoutFolder = "UI/Layout2Archive";
const char* const kLayoutFile = "Common.Product.100.Nin_Ounce_NVN2.bntx.zs";
const std::string kLayoutKey = "layout/";   // (a slot's key: an icon's name has no '/')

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
bool read_icon(const std::string& name, game_tex::Image& out) {
    const std::string file = name + ".bntx.zs";
    bool ok = false;
    mkwvk::ui::game_files(kFolder, file.c_str(), [&](const std::string& found, const std::vector<unsigned char>& bytes) {
        if (ok || found != file) return;   // (the ending matched a longer name)
        game_tex::Bntx bntx;
        ok = bntx.parse(std::vector<unsigned char>(bytes)) && !bntx.entries.empty() && bntx.decode(bntx.entries[0], out);
    });
    if (ok) out = shrink(std::move(out), kMaxSide);
    return ok;
}

/// the texture `name` of the layouts' archive (the menus' own pictures, the world map among them), or false
bool read_layout(const std::string& name, game_tex::Image& out) {
    bool ok = false;
    mkwvk::ui::game_files(kLayoutFolder, kLayoutFile, [&](const std::string& found, const std::vector<unsigned char>& bytes) {
        if (ok || found != kLayoutFile) return;
        game_tex::Bntx bntx;
        const game_tex::Bntx::Entry* e = nullptr;
        ok = bntx.parse(std::vector<unsigned char>(bytes)) && (e = bntx.find(name.c_str())) && bntx.decode(*e, out);
    });
    if (ok) out = shrink(std::move(out), kLayoutMaxSide);
    return ok;
}

void reader() {
    std::unique_lock<std::mutex> lk(mu);
    for (;;) {
        cv.wait(lk, [] { return !asked.empty(); });
        const std::string name = asked.front();
        asked.pop_front();
        lk.unlock();
        game_tex::Image img;
        const bool layout = name.compare(0, kLayoutKey.size(), kLayoutKey) == 0;
        const bool ok = layout ? read_layout(name.substr(kLayoutKey.size()), img) : read_icon(name, img);
        if (!ok) log("the Tracker's picture " + name + " could not be read from the game's files");
        lk.lock();
        Slot& s = slots[name];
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

const mkwvk::ui::Art* icon(const char* name) { return name ? get(name) : nullptr; }
const mkwvk::ui::Art* layout_art(const char* name) { return name ? get(kLayoutKey + name) : nullptr; }
}
