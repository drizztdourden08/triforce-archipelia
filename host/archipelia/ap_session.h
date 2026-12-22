/* Archipelia: one connected seed. Takes the lines the renderer sends down, runs watch, deliver and deathlink, queues the
   lines that go up. No game and no OS in here: the game is an ApGameData, the clock a parameter. */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "ap_bindgate.h"
#include "ap_deathlink.h"
#include "ap_deliver.h"
#include "ap_owed.h"
#include "ap_watch.h"

#define AP_STATE_EVERY_NS 250000000LL   /* the seed flag is read four times a second */

/* where the room file of a seed lives; 1 and `out` filled, 0 no place for one */
typedef int (*ApRoomPathFn)(void *user, const char *seed_key, char *out, size_t cap);

typedef struct ApSession {
    int active;
    ApShared sh;
    ApWatch watch;
    ApDeliver deliver;
    ApOwed owed;
    ApDeathlink dl;
    ApRoomPathFn room_path;
    void *room_user;
    char path[1024];
    uint32_t h_seed;
    int state;              /* the last H sent: -3 none yet, -2 title, -1 nomod, 0 unlinked, 1 linked, 2 foreign */
    ApBindGate *bind;       /* this run's save file (ap_bindgate.h); NULL: no gate */
    ApBinding label;        /* the room as S names it: slot, game, room (kept with the binding) */
    int auto_tried;         /* a new game was linked as fresh in this play (linked_state), not tried again until the state moves on */
    int fresh;              /* this save was linked as fresh in this play and its start-given checks (`F`) are not taken yet */
    int64_t next_state_ns;
} ApSession;

void ap_session_init(ApSession *s, ApRoomPathFn room_path, void *room_user);
void ap_session_set_bind(ApSession *s, ApBindGate *bind);            /* the save file's gate: a foreign save file is `foreign` */
void ap_session_free(ApSession *s);
void ap_session_end(ApSession *s);                                   /* `X`, or the service went away: room file saved */
void ap_session_line(ApSession *s, const ApGameData *gd, char *line, int64_t now);   /* one whole down line, no '\n' */
void ap_session_tick(ApSession *s, const ApGameData *gd, int64_t now);
int ap_session_pop(ApSession *s);                                    /* the next byte to send up, -1 none */
