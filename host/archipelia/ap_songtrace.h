/* Archipelia: the song sheet's trace, HOS_AP_SONG_TRACE=1 (ap_songtrace.c) */
#pragma once
#include <stdint.h>

int ap_songtrace_on(void);
const char *ap_songtrace_name(uint32_t id);                       /* the game's own name of a song, for the log */
void ap_songtrace(const char *fmt, ...);                          /* one line, when the trace is on */
void ap_songtrace_selected(uint32_t id, int learned);             /* one line when the selection changed */
void ap_songtrace_display(uint32_t was, uint32_t now, uint32_t kind);   /* the sheet opened or closed */
