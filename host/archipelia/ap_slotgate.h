/* Archipelia: the slot gate. Which save of this run's save file is in play, whether the room may use it (ap_slotbind.h has
   the rule), and the seed each slot is written in. The file gate (ap_bindgate.c) asks it once the save file is the room's,
   so the session never links, watches or sends a save made in another seed, or outside any run, even in the room's own
   save file (I-78: a file adopted by a room keeps its older seeds' autosaves). Pure logic: the slots file is an ApBindIo.

   What it is told (ap_slothook.c, from host/nn_fs.c and the tick):
   - opened: the game read a slot's progress.sav, which it does when it loads that save (host/hos_bench.c found it so);
   - play: whether a save is loaded, each tick: the slot read last is the save in play; a save loaded with no slot read
     since the last one was taken is a new game, which belongs to the run it is played in;
   - wrote: the game opened a slot's file to write it: the slot takes the seed of the play that writes it (judged by the
     last check), or loses its seed when no run judged that play (written outside any room, or at the title). A play's
     write before its first check (a new game saves at once) takes the play's seed when the check comes (I-79). */
#pragma once
#include <stdatomic.h>
#include <stddef.h>
#include "ap_bindgate.h"   /* ApBindIo */
#include "ap_slotbind.h"

typedef struct ApSlotGate {
    ApBindIo io;
    int on;                  /* an ApBindIo was given (no folder known: no gate, every save passes) */
    atomic_flag busy;        /* (the game's loading and saving threads come here as well as its main thread) */
    int loaded;              /* the slots file was read */
    ApSlotSeeds seeds;       /* what it holds */
    int opened;              /* the slot whose progress the game read last and no play took yet, -1 none */
    int in_play;             /* a save was loaded at the last tick */
    int play_slot;           /* the slot the save in play was loaded from; -1 a new game, or not known */
    int judged;              /* a check judged this play: what it writes takes play_seed */
    int pending;             /* a slot this play wrote before a check judged it, -1 none: it takes play_seed once judged */
    char play_seed[AP_BIND_SEED], play_room[AP_BIND_ROOM];
} ApSlotGate;

void ap_slotgate_init(ApSlotGate *g, const ApBindIo *io);
void ap_slotgate_opened(ApSlotGate *g, int slot);   /* any thread: the game read slot `slot`'s progress (it loads it) */
void ap_slotgate_play(ApSlotGate *g, int save_loaded);   /* the game thread, every tick */
/* The save in play, with the run's seed and the file's room label: AP_BIND_OURS the room may use it (a new game, a slot
   written in this seed, or an unrecorded slot whose loaded save carries this seed's own flag, `linked`, recorded now);
   AP_BIND_OTHER or AP_BIND_PROGRESS it may not, `why` says so (ap_slotbind.h ap_slot_why) */
int ap_slotgate_check(ApSlotGate *g, const char *seed, int linked, const char *room, char *why, size_t cap);
void ap_slotgate_wrote(ApSlotGate *g, int slot);    /* any thread: the game writes slot `slot` */
int ap_slotgate_new_game(ApSlotGate *g);            /* the save in play is a new game (no slot read for it): 1 (I-79) */
int ap_slotgate_slot(ApSlotGate *g);                /* the slot of the save in play, -1 none (for the log) */
int ap_slotgate_seeds(ApSlotGate *g, ApSlotSeeds *out);   /* each slot's seed now (the Load list's marks): 0 no gate */
