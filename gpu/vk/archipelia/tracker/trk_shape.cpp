// Archipelia: a picture's shape alone (see trk_shape.h)
#include "trk_shape.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <utility>
#include <vector>
#include "trk_icons.h"
#include "imgui_internal.h"   // (RegisterUserTexture)

namespace ap::trk {
namespace {
constexpr float kFill = 0.35f;   // (the inside's part of the rim's strength)
constexpr float kRim = 0.05f;    // (the rim's width, of the picture's longer side)

/// each pixel's least alpha within r along one axis, past the picture's border counted as clear
void least(const std::vector<unsigned char>& in, std::vector<unsigned char>& out, int lines, int len, int line_step, int step, int r) {
    for (int l = 0; l < lines; l++)
        for (int i = 0; i < len; i++) {
            unsigned char low = i < r || i + r >= len ? 0 : 255;
            for (int k = i - r; low && k <= i + r; k++) low = std::min(low, in[l * line_step + k * step]);
            out[l * line_step + i * step] = low;
        }
}
}

const mkwvk::ui::Art* shape_of(const mkwvk::ui::Art* t) {
    static std::unordered_map<ImTextureData*, mkwvk::ui::Art> made;   // (the pictures live on, so do their shapes; a node's address stays)
    if (!t || !t->tex) return nullptr;
    const auto at = made.find(t->tex);
    if (at != made.end()) return &at->second;
    if (t->tex->Format != ImTextureFormat_RGBA32 || !t->tex->GetPixels()) return nullptr;
    const int w = t->tex->Width, h = t->tex->Height, n = w * h;
    const unsigned char* in = (const unsigned char*)t->tex->GetPixels();
    std::vector<unsigned char> alpha(n), across(n), inside(n);
    for (int i = 0; i < n; i++) alpha[i] = in[i * 4 + 3];
    const int r = std::max(1, (int)(std::max(w, h) * kRim));
    least(alpha, across, h, w, w, 1, r), least(across, inside, w, h, 1, w, r);
    ImTextureData* copy = IM_NEW(ImTextureData)();
    copy->Create(ImTextureFormat_RGBA32, w, h);
    unsigned char* out = (unsigned char*)copy->GetPixels();
    for (int i = 0; i < n; i++, out += 4) {
        const float part = 1.0f - (1.0f - kFill) * (inside[i] / 255.0f);   // (1 on the rim, kFill well inside)
        out[0] = out[1] = out[2] = 255, out[3] = (unsigned char)(alpha[i] * part);
    }
    copy->UseColors = true;
    ImGui::RegisterUserTexture(copy);
    return &(made[t->tex] = mkwvk::ui::Art{copy, t->w, t->h, true});
}

void draw_rim(mkwvk::ui::Ctx& c, const mkwvk::ui::Art* t, ImVec2 a, ImVec2 b, ImU32 col) {
    const float gold = std::max(1.0f, (b.x - a.x) * 0.035f), dark = gold * 2.2f;   // (a dark edge outside the gold one: it stands off a bright sky too)
    for (const auto& [off, ink] : {std::pair<float, ImU32>{dark, IM_COL32(20, 14, 6, 90)}, {gold, col}})
        for (int i = 0; i < 8; i++) {
            const float x = off * std::cos(i * 0.785398f), y = off * std::sin(i * 0.785398f);
            draw_icon_tinted(c, t, ImVec2(a.x + x, a.y + y), ImVec2(b.x + x, b.y + y), ink);
        }
}

void draw_silhouette(mkwvk::ui::Ctx& c, const mkwvk::ui::Art* t, ImVec2 a, ImVec2 b) {
    const mkwvk::ui::Art* shape = shape_of(t);
    if (!shape) return;
    const float k = std::min((b.x - a.x) / t->w, (b.y - a.y) / t->h), w = t->w * k * 0.5f, h = t->h * k * 0.5f;
    const ImVec2 m((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
    mkwvk::ui::image(c, shape, ImVec2(m.x - w, m.y - h), ImVec2(m.x + w, m.y + h), IM_COL32(225, 228, 235, 130));
}
}
