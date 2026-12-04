/* Archipelia: HOS_AP_LOAD_TRACE=1 logs what the game's Load list (the screen of vtable 0x84c0eba0, host/oot_autoload.h
   OOT_AUTOLOAD_FILES) changes in its memory as its cursor moves, to find which save each of its entries shows (I-78).

   Why: the list's entries are a carousel's places, not saves (host/hos_bench.c: entry 2 focused loaded slot_05), and no
   field of the screen is known to say which slot a place shows; the only link the host sees is the slot whose progress.sav
   the game reads when one is loaded (ap_slothook.c logs it). With this on, each change of the focused place logs it, and the
   screen's and each place's 32-bit words that changed since the last log and now hold a small number (-1 to 63): the field
   that follows the cursor, read against the slots loaded, would say. Nothing is written. The traces found none (load-trace-46):
   the places are the saves sorted by time (ap_loadorder.h), and the marks (ap_loadlist.c) log each place's slot and box
   once an opening. Kept as a tool for the next layout question: off unless the variable is set, one getenv the first time. */
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ap_guest.h"
#include "ap_loadscreen.h"   /* AP_LOAD_LIST_VTABLE */
#include "ap_loadtrace.h"

enum { SCREEN_WORDS = 0x1000 / 4, ENTRY_WORDS = 0x200 / 4, PLACES = 16 };

/* (as host/oot_menu.c each_entry: +136 the list's head, +144 its first node, +156 an entry's offset from its node) */
static int places(uint64_t screen, uint64_t *entry, int *focused) {
    int32_t off = 0;
    ap_peek(screen + 156, &off, 4);
    int n = 0, best = 0;
    *focused = -1;
    for (uint64_t node = ap_peek64(screen + 144); node && node != screen + 136 && n < PLACES; n++, node = ap_peek64(node + 8)) {
        entry[n] = node - (uint64_t)(int64_t)off;
        uint8_t state = 0;
        if (ap_peek(ap_peek64(entry[n] + 24) + 56, &state, 1) && state > best) best = state, *focused = n;
    }
    return n;
}

static void diff(const char *what, int place, const int32_t *was, const int32_t *now, int words) {
    char line[1024];
    int at = 0;
    for (int i = 0; i < words && at < (int)sizeof line - 32; i++)
        if (was[i] != now[i] && now[i] >= -1 && now[i] < 64) at += snprintf(line + at, sizeof line - (size_t)at, " +%#x=%d", i * 4, now[i]);
    if (at) hos_log("archipelia load trace: %s %d:%s", what, place, line);
}

void ap_loadtrace_tick(uint64_t screen) {
    static int on = -1;
    static atomic_flag busy = ATOMIC_FLAG_INIT;
    static int32_t screen_was[SCREEN_WORDS], entry_was[PLACES][ENTRY_WORDS];
    static int focus_was = -2;
    if (on < 0) on = getenv("HOS_AP_LOAD_TRACE") && getenv("HOS_AP_LOAD_TRACE")[0] == '1';
    if (!on || ap_peek64(screen) != AP_LOAD_LIST_VTABLE || atomic_flag_test_and_set(&busy)) return;
    uint64_t entry[PLACES];
    int focused;
    const int n = places(screen, entry, &focused);
    if (focused != focus_was) {
        static int32_t now[SCREEN_WORDS];
        hos_log("archipelia load trace: screen %#llx, %d places, place %d focused", (unsigned long long)screen, n, focused);
        if (ap_peek(screen, now, sizeof now)) diff("screen", 0, screen_was, now, SCREEN_WORDS), memcpy(screen_was, now, sizeof now);
        for (int i = 0; i < n; i++) {
            int32_t words[ENTRY_WORDS];
            if (ap_peek(entry[i], words, sizeof words)) diff("place", i, entry_was[i], words, ENTRY_WORDS), memcpy(entry_was[i], words, sizeof words);
        }
        focus_was = focused;
    }
    atomic_flag_clear(&busy);
}
