/* Archipelia: the song sheet, logged (HOS_AP_SONG_TRACE=1): opened and closed, the selection, A taken or refused and why, the
   song handed to the game's judge and what the judge made of it. Reads nothing of the game by itself */
#include "ap_songtrace.h"
#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include "../hos.h"
#include "ap_songrule.h"

#define SHEET 1u   /* (the ocarina's display mode of the song sheet, +0x278) */

static atomic_uint selected = AP_SONG_NONE + 1;   /* the last one told; none yet */

int ap_songtrace_on(void) {
    static atomic_int on = -1;
    int v = atomic_load_explicit(&on, memory_order_relaxed);
    if (v < 0) {
        const char *e = getenv("HOS_AP_SONG_TRACE");
        v = e && e[0] == '1';
        atomic_store_explicit(&on, v, memory_order_relaxed);
    }
    return v;
}

const char *ap_songtrace_name(uint32_t id) {   /* (the game's table, 0x83f1fdb0) */
    static const char *const names[AP_SONG_NONE] = {
        "ZeldaLullaby", "EponaSong", "SariaSong", "SunSong", "TimeSong", "StormSong", "ForestMinuet",
        "FireBolero", "WaterSerenade", "SpiritRequiem", "ShadowNocturne", "LightPrelude", "ScarecrowSong"};
    return id < AP_SONG_NONE ? names[id] : "none";
}

void ap_songtrace(const char *fmt, ...) {
    if (!ap_songtrace_on()) return;
    char line[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(line, sizeof line, fmt, args);
    va_end(args);
    hos_log("archipelia song trace: %s", line);
}

void ap_songtrace_selected(uint32_t id, int learned) {
    if (!ap_songtrace_on() || atomic_exchange(&selected, id) == id) return;
    ap_songtrace("selected %u %s, %s", id, ap_songtrace_name(id), learned ? "learned" : "not learned");
}

void ap_songtrace_display(uint32_t was, uint32_t now, uint32_t kind) {
    if (!ap_songtrace_on() || was == now || (was != SHEET && now != SHEET)) return;
    if (now == SHEET) atomic_store(&selected, AP_SONG_NONE + 1);
    ap_songtrace("sheet %s (display mode %u -> %u, ocarina kind %u)", now == SHEET ? "opened" : "closed", was, now, kind);
}
