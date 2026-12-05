/* Archipelia chest tool: the state of the ask under way, shared by its steps (ap_chest_tool.c: the age, the teleport and
   the settling; ap_chest_try.c: the stand points, A and the verdict) */
#pragma once
#include <stdint.h>
#include "../hos.h"
#include "ap_chest_ask.h"
#include "ap_chest_clear.h"
#include "ap_chest_press.h"
#include "ap_chest_stand.h"
#include "ap_gamedata.h"

enum { CHEST_IDLE, CHEST_AGE, CHEST_GO, CHEST_SETTLE, CHEST_HOLD, CHEST_PRESS, CHEST_WATCH, CHEST_CLOSE };

typedef struct ApChestRun {
    int state, tries, told, frames, restarts;
    int64_t since, next, quiet;   /* (the state's start, the next ask or press, the last time an event played) */
    int64_t began;                 /* when the age, teleport and settle steps began: their waits are capped from it */
    ApChestClear clear;            /* the A presses on an event the tool did not start (ap_chest_clear.h) */
    ApChestAsk a;
    int spot, placed;              /* the stand point tried (ap_chest_spot; -1 before the first), 1 once Link was put */
    ApChestSpot at;                /* where it puts Link */
    float link[3];                 /* Link's position, read when a line is logged */
    char prompt[64];               /* the game's A prompt, this frame */
    int step_frames;               /* the game's frames and the time in the step, when a line is logged */
    int64_t step_ns;
    int open_before, near_before[AP_CHEST_NEAR_MAX];   /* the flags when A was sent */
    /* the spots so far: tried, left out (nearer another chest), Open offered, Link pushed off, the last prompt read Empty
       or nothing, read something else (other_prompt), A opened a chest near it, an event played and no flag changed */
    int tried, skipped, offered, pushed, empty, other, opened_near, no_change;
    char other_prompt[64];
} ApChestRun;

/* this frame's reading of the game, for the steps */
typedef struct ApChestSeen {
    int event, open, frames;       /* an event plays; the chest's flag (1, 0, -1 not in the game data); this step's frames */
    int64_t in, now;               /* time in this step; now */
    ApGameData *gd;
} ApChestSeen;

void ap_chest_enter(ApChestRun *r, int state, int64_t now);
void ap_chest_stop(ApChestRun *r, const char *verb, const char *why);   /* the result line; the ask is over */
/* " [spot k/24 ...: put at, Link at, prompt, frames]" for a step's or a result's line; "" before Link was put */
const char *ap_chest_context(ApChestRun *r);

/* ap_chest_try.c: Link to the stand point, the first one when none was tried yet (else the same one again, after an event
   stopped the hold) */
void ap_chest_at_spot(ApChestRun *r, int64_t now);
/* ap_chest_try.c: one frame of CHEST_HOLD, CHEST_PRESS, CHEST_WATCH or CHEST_CLOSE */
void ap_chest_try_step(ApChestRun *r, Ctx *c, uint64_t actor, const ApChestSeen *s);
/* ap_chest_giveup.c: the failed result once no stand point is left */
void ap_chest_give_up(ApChestRun *r);
