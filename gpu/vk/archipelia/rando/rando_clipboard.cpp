// Archipelia: the text clipboard (see rando_clipboard.h)
#include "rando_clipboard.h"
#ifdef _WIN32
#include <windows.h>
#endif

namespace ap::rando {
bool clipboard_set(const std::string& utf8) {
#ifdef _WIN32
    const int n = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (n <= 0 || !OpenClipboard(nullptr)) return false;
    bool ok = false;
    if (HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (size_t)n * sizeof(wchar_t))) {
        if (auto* p = static_cast<wchar_t*>(GlobalLock(mem))) {
            MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, p, n);
            GlobalUnlock(mem);
            EmptyClipboard();
            ok = SetClipboardData(CF_UNICODETEXT, mem) != nullptr;
        }
        if (!ok) GlobalFree(mem);   // (a clipboard that took it owns it now)
    }
    CloseClipboard();
    return ok;
#else
    (void)utf8;
    return false;
#endif
}
}
