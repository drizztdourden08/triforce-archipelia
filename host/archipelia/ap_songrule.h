/* Archipelia: whether A on the game's song sheet may hand the chosen song over (ap_songsheet.c). Plain logic, no game memory:
   tests/archipelia/songrule_test.c. The values are the game's ocarina manager's own (docs/archipelia/song-sheet.md) */
#pragma once

#define AP_SONG_NONE 13u   /* (the game's own "no melody": ids 0 to 12, 12 the Scarecrow's Song) */

enum { AP_SONG_KIND_FIELD = 1, AP_SONG_KIND_EVENT = 3 };   /* the two waits for notes the game opens the sheet in */

typedef struct ApSongState {
    unsigned kind;     /* what the ocarina is out for (+0x230) */
    unsigned result;   /* 0 while it waits for a song, 1 played right, 2 wrong (+0x114) */
    unsigned id;       /* the sheet's selected song */
    int learned;       /* the game's learned flag of that song (+0x264 + id) */
    int example;       /* the sheet plays a song's notes as an example (+0x288) */
} ApSongState;

/* 0: A hands the song over; else why not, and A stays the game's */
static inline const char *ap_song_refusal(const ApSongState *s) {
    if (s->kind != AP_SONG_KIND_FIELD && s->kind != AP_SONG_KIND_EVENT) return "the ocarina does not wait for a song";
    if (s->result != 0) return "a song has its result already";
    if (s->id >= AP_SONG_NONE) return "no song is selected";
    if (!s->learned) return "the song is not learned";
    if (s->example) return "the sheet plays an example";
    return 0;
}
