// Archipelia: a part of a draw list in grey shades (see ap_grey.h).
#include "ap_grey.h"
#include "imgui_internal.h"   // (RegisterUserTexture)
#include <unordered_map>

namespace ap {
namespace {
std::unordered_map<ImTextureData*, ImTextureData*> g_grey;   // (a picture's greyscale copy, made once; the pictures live on)

unsigned char luma(unsigned r, unsigned g, unsigned b) { return (unsigned char)((r * 299 + g * 587 + b * 114) / 1000); }

bool is_font(const ImTextureData* t) {
    for (const ImTextureData* f : ImGui::GetIO().Fonts->TexList)
        if (f == t) return true;
    return false;
}

/// src's greyscale copy, or null when src has no pixels kept or is not a coloured picture
ImTextureData* grey_of(ImTextureData* src) {
    const auto at = g_grey.find(src);
    if (at != g_grey.end()) return at->second;
    if (!src || src->Format != ImTextureFormat_RGBA32 || !src->GetPixels() || is_font(src)) return nullptr;
    ImTextureData* t = IM_NEW(ImTextureData)();
    t->Create(ImTextureFormat_RGBA32, src->Width, src->Height);
    const unsigned char* in = (const unsigned char*)src->GetPixels();
    unsigned char* out = (unsigned char*)t->GetPixels();
    for (int i = 0, n = src->Width * src->Height; i < n; i++, in += 4, out += 4) out[0] = out[1] = out[2] = luma(in[0], in[1], in[2]), out[3] = in[3];
    t->UseColors = true;
    ImGui::RegisterUserTexture(t);
    g_grey[src] = t;
    return t;
}
}  // namespace

GreyScope grey_begin(ImDrawList* d) {
    const ImVec2 lo = d->GetClipRectMin(), hi = d->GetClipRectMax();
    d->PushClipRect(ImVec2(lo.x - 1, lo.y - 1), ImVec2(hi.x + 1, hi.y + 1), false);   // (a clip rect of its own starts a draw command of its own)
    return {d, d->VtxBuffer.Size, d->CmdBuffer.Size - 1};
}

void grey_end(const GreyScope& s) {
    ImDrawList* d = s.list;
    for (int i = s.vtx; i < d->VtxBuffer.Size; i++) {
        ImDrawVert& v = d->VtxBuffer[i];
        const unsigned char l = luma(v.col & 0xFF, v.col >> 8 & 0xFF, v.col >> 16 & 0xFF);
        v.col = (v.col & 0xFF000000u) | (ImU32)l << 16 | (ImU32)l << 8 | l;
    }
    for (int i = s.cmd; i < d->CmdBuffer.Size; i++) {   // (an empty command is left as it is: it takes its state from the next draw)
        ImDrawCmd& cmd = d->CmdBuffer[i];
        if (!cmd.ElemCount || !cmd.TexRef._TexData) continue;
        if (ImTextureData* g = grey_of(cmd.TexRef._TexData)) cmd.TexRef = g->GetTexRef();   // (as a texture: ImTextureRef(void*) would take the pointer for a backend id)
    }
    d->PopClipRect();
}
}  // namespace ap
