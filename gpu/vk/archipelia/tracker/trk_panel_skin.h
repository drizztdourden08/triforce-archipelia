// Archipelia: the pause panel's own header and background as ready tinted images in the skin (docs/archipelia/tracker.md,
// Placement). Included by vk_game_tex.h after make_tinted, and called from make_skin: the textures are the owner's own game
// files (the Common archive's BNTX), made at run time, never shipped. All optional: one missing leaves the others (the skin stays
// valid), and the Tracker's drawing falls back (trk_draw_tabs.cpp, trk_backdrop.cpp)
#pragma once
#include <string>

namespace ap::trk {
/// the colours, linear, measured against the game's own pictures: black + (white - black) x the texture
constexpr mkwvk::game_tex::Lin kBandBlack{0, 0, 0}, kBandWhite{0.2824f, 0.2078f, 0.2078f};            // MenuHeader_00
constexpr mkwvk::game_tex::Lin kPlateBlack{0.0941f, 0.0314f, 0}, kPlateWhite{0.2157f, 0.1255f, 0.0275f};   // MenuHeaderSelect_00..03
constexpr mkwvk::game_tex::Lin kBgWhite{0.659f, 0.4564f, 0.4564f};                                     // MenuOpenBg_00

/// "panel_band", "panel_tab_0".."panel_tab_3" (the + menu's four plates), "panel_bg" (the Key Items page's left half, opaque; the
/// right half is it mirrored)
template <class B, class S>
void add_panel_skin(const B& bntx, S& skin) {
    namespace gt = mkwvk::game_tex;
    auto read = [&](const std::string& name, gt::Image& img) {
        const auto* e = bntx.find(name.c_str());
        return e && bntx.decode(*e, img);
    };
    gt::Image img;
    if (read("MenuHeader_00", img)) skin.images.push_back({"panel_band", gt::make_tinted(img, kBandBlack, kBandWhite)});
    for (int i = 0; i < 4; i++) {
        const std::string name = "MenuHeaderSelect_0" + std::to_string(i);
        if (read(name, img)) skin.images.push_back({"panel_tab_" + std::to_string(i), gt::make_tinted(img, kPlateBlack, kPlateWhite)});
    }
    if (!read("MenuOpenBg_00", img)) return;
    if (img.mask) {   // (a one-channel texture: its value is in the alpha bytes)
        for (size_t i = 0; i + 3 < img.rgba.size(); i += 4) img.rgba[i] = img.rgba[i + 1] = img.rgba[i + 2] = img.rgba[i + 3];
        img.mask = false;
    }
    gt::Image bg = gt::make_tinted(img, gt::Lin{0, 0, 0}, kBgWhite);
    for (size_t i = 3; i < bg.rgba.size(); i += 4) bg.rgba[i] = 255;
    skin.images.push_back({"panel_bg", std::move(bg)});
}
}
