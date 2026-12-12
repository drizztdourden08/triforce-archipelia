// Archipelia: a picture's shape alone (see trk_shape.h)
#include "trk_shape.h"
#include <algorithm>
#include <unordered_map>
#include "imgui_internal.h"   // (RegisterUserTexture)

namespace ap::trk {
const mkwvk::ui::Art* shape_of(const mkwvk::ui::Art* t) {
    static std::unordered_map<ImTextureData*, mkwvk::ui::Art> made;   // (the pictures live on, so do their shapes; a node's address stays)
    if (!t || !t->tex) return nullptr;
    const auto at = made.find(t->tex);
    if (at != made.end()) return &at->second;
    if (t->tex->Format != ImTextureFormat_RGBA32 || !t->tex->GetPixels()) return nullptr;
    ImTextureData* copy = IM_NEW(ImTextureData)();
    copy->Create(ImTextureFormat_RGBA32, t->tex->Width, t->tex->Height);
    const unsigned char* in = (const unsigned char*)t->tex->GetPixels();
    unsigned char* out = (unsigned char*)copy->GetPixels();
    for (int i = 0, n = copy->Width * copy->Height; i < n; i++, in += 4, out += 4) out[0] = out[1] = out[2] = 255, out[3] = in[3];
    copy->UseColors = true;
    ImGui::RegisterUserTexture(copy);
    return &(made[t->tex] = mkwvk::ui::Art{copy, t->w, t->h, true});
}

void draw_silhouette(mkwvk::ui::Ctx& c, const mkwvk::ui::Art* t, ImVec2 a, ImVec2 b) {
    const mkwvk::ui::Art* shape = shape_of(t);
    if (!shape) return;
    const float k = std::min((b.x - a.x) / t->w, (b.y - a.y) / t->h), w = t->w * k * 0.5f, h = t->h * k * 0.5f;
    const ImVec2 m((a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f);
    const float e = std::max(1.0f, (b.x - a.x) * 0.03f);
    const auto put = [&](float dx, float dy, ImU32 col) {
        mkwvk::ui::image(c, shape, ImVec2(m.x - w + dx, m.y - h + dy), ImVec2(m.x + w + dx, m.y + h + dy), col);
    };
    const ImVec2 edge[4] = {{-e, 0}, {e, 0}, {0, -e}, {0, e}};
    for (const ImVec2& o : edge) put(o.x, o.y, IM_COL32(0, 0, 0, 90));
    put(0, 0, IM_COL32(196, 200, 210, 120));
}
}
