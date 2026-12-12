/* Archipelia: when A on the game's song sheet hands the chosen song over (host/archipelia/ap_songrule.h), plain logic.
   Prints "song rule ok" when every check held. */
#include <stdio.h>
#include "ap_songrule.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static ApSongState ready(unsigned id) {
    const ApSongState s = {.kind = AP_SONG_KIND_FIELD, .result = 0, .id = id, .learned = 1, .example = 0};
    return s;
}

int main(void) {
    ApSongState s;
    for (unsigned id = 0; id < AP_SONG_NONE; id++) { s = ready(id); CHECK(!ap_song_refusal(&s)); }
    s = ready(4), s.kind = AP_SONG_KIND_EVENT; CHECK(!ap_song_refusal(&s));   /* (an event that asks for a song) */
    s = ready(4), s.kind = 2; CHECK(ap_song_refusal(&s));                     /* (a lesson) */
    s = ready(4), s.result = 1; CHECK(ap_song_refusal(&s));
    s = ready(4), s.learned = 0; CHECK(ap_song_refusal(&s));
    s = ready(4), s.example = 1; CHECK(ap_song_refusal(&s));
    s = ready(AP_SONG_NONE); CHECK(ap_song_refusal(&s));
    if (!failed) printf("song rule ok\n");
    return failed != 0;
}
