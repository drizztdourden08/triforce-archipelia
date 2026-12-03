/* Archipelia: the gate of this run's save file. A room may read and write a loaded save only when the save file is the
   room's (ap_bind.h has the rule): the gate says so, and binds an empty file on its first use. The session asks it before it
   reports a save as linked, so no check of a foreign save file is ever watched or sent; ap_link.c asks it while no room is
   joined and a seed mod is on, so a file played offline with the seed is bound too. Pure logic: the file is an ApBindIo. */
#pragma once
#include <stddef.h>
#include "ap_bind.h"

typedef struct ApBindIo {
    void *user;
    int (*read)(void *user, char *buf, size_t cap);   /* the binding file's text: bytes, -1 none */
    int (*write)(void *user, const char *text);       /* 1 written */
} ApBindIo;

typedef struct ApBindGate {
    ApBindIo io;
    int on;              /* an ApBindIo was given (no file known: no gate, everything passes) */
    int has_save;        /* the file held a save when this run started, or was bound in this run */
    int loaded;          /* the binding file was read */
    ApBinding file;      /* what it holds */
    int verdict;         /* the last check's (ap_bind.h AP_BIND_*), AP_BIND_FREE before the first */
    char why[256];       /* why the last check refused, "" when it did not */
} ApBindGate;

void ap_bindgate_init(ApBindGate *g, const ApBindIo *io, int had_save);
/* A save is loaded and the game has the seed's flag (its mod is on). 1: the save file is the seed's (bound now when this is
   its first use; the labels of `label`, when given, kept with it), its checks may go to the room. 0: it is not (g->why).
   linked: the save carries the seed's own flag, which only a link to this seed sets: an unbound file with saves whose loaded
   save is linked is the seed's (a file played before bindings existed) and is bound */
int ap_bindgate_check(ApBindGate *g, const char *seed, int linked, const ApBinding *label);
