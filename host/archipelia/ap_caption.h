/* Archipelia: when a save was made, as the game's Load list shows and sorts it, read from the save's caption.sav
   ("<save folder>/save/<uid>/slot_NN/caption.sav"). Header only, C99.

   The file starts with a table of (key hash, value) pairs, two little-endian 32-bit words each, then the save's picture
   (a JPEG to the end of the file). Six of the keys hold the save's local time; they were told apart by their values
   against the times the Load list showed for six saves (X:/triforce-build/runs/load-order-46, 12-03: 12/2/2026 9:41 p.m.
   was year 2026, month 12, day 2, hour 21, minute 41, the second 56). gpu/vk/save_file_rows.h caption_time looks for a
   calendar time laid out as bytes and finds none in these files: this is the form they have. */
#pragma once
#include <stddef.h>
#include <stdint.h>

enum { AP_CAPTION_PARTS = 6 };   /* year, month, day, hour, minute, second */

static inline uint32_t ap_caption_u32(const unsigned char *b) {
    return (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
}

/* The save's time as one number that sorts as the time does (later is larger), 0 when the six parts are not all there
   or one is out of range. Only the bytes before the picture (its first FF D8 FF) are read */
static inline int64_t ap_caption_time(const unsigned char *b, size_t n) {
    size_t end = n;
    for (size_t i = 0; i + 2 < n; i++)
        if (b[i] == 0xFF && b[i + 1] == 0xD8 && b[i + 2] == 0xFF) { end = i; break; }
    static const uint32_t keys[AP_CAPTION_PARTS] = {0x9811a3f7u, 0xdfd840d3u, 0xbd46f485u, 0x23f3d75eu, 0x27853bf7u, 0x5ee50bedu};
    int64_t part[AP_CAPTION_PARTS];
    int found = 0;
    for (int k = 0; k < AP_CAPTION_PARTS; k++) part[k] = -1;
    for (size_t i = 0; i + 8 <= end && found < AP_CAPTION_PARTS; i += 4) {
        const uint32_t key = ap_caption_u32(b + i);
        for (int k = 0; k < AP_CAPTION_PARTS; k++)
            if (key == keys[k] && part[k] < 0) { part[k] = ap_caption_u32(b + i + 4), found++; break; }
    }
    if (found < AP_CAPTION_PARTS) return 0;
    const int64_t y = part[0], mo = part[1], d = part[2], h = part[3], mi = part[4], s = part[5];
    if (y < 2025 || y > 9999 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || s > 59) return 0;
    return ((((y * 13 + mo) * 32 + d) * 24 + h) * 60 + mi) * 60 + s;
}
