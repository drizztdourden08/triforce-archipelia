/* Archipelia: the lines the host sends up (a byte queue) and the state every module of one session shares. */
#pragma once
#include <stddef.h>
#include "ap_wire.h"
#include "ap_roomfile.h"

typedef struct ApOut { char *buf; size_t len, cap, pos, dropped; } ApOut;
void ap_out_init(ApOut *o);
void ap_out_free(ApOut *o);
void ap_out_clear(ApOut *o);
int ap_out_line(ApOut *o, char kind, int n, const char *const *field);   /* 1 queued */
int ap_out_one(ApOut *o, char kind, const char *field);                  /* a line with one field */
int ap_out_info(ApOut *o, const char *fmt, ...);                         /* an `I` line, text cut to fit */
int ap_out_pop(ApOut *o);                                                /* next byte 1..255, -1 none */

/* what watch, deliver and deathlink share: the up queue, the room file and whether it must be written */
typedef struct ApShared {
    ApOut out;
    ApRoomFile room;
    int room_dirty;
    char seed_key[13];
} ApShared;
