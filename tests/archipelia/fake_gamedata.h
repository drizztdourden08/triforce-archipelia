/* Archipelia tests: ApGameData over an in-memory table. A flag exists once it was made (fake_flag); a setter works on a
   flag that exists and is logged in order. No game, no windows.h. */
#ifndef FAKE_GAMEDATA_H
#define FAKE_GAMEDATA_H
#include <stdint.h>
#include "ap_gamedata.h"

#define FAKE_FLAGS 1024
#define FAKE_KEYS 256
#define FAKE_LOG 1024

typedef struct FakeGame {
    int ready, event_playing, keys_unreadable, no_link, kills;   /* no_link: kill_link finds no Link; kills: lives it took */
    struct { uint32_t hash; int value; } flag[FAKE_FLAGS];
    int n_flags;
    int has_life; int64_t life;
    struct { uint32_t hash; int64_t value; } ints[64];   /* Int flags (fake_int), read by get_int */
    int n_ints;
    uint64_t collected_key[FAKE_KEYS];
    int n_collected;
    struct { uint32_t hash; int value; int is_int; } log[FAKE_LOG];   /* every setter that ran, in order */
    int n_log;
    int hold_writes;   /* 1: the setters answer 1 and change nothing (a game that does not take a write) */
} FakeGame;

void fake_init(FakeGame *g, ApGameData *gd);
void fake_flag(FakeGame *g, uint32_t hash, int value);               /* makes the flag, or sets its value directly (no log) */
void fake_named(FakeGame *g, const char *prefix, const char *key, int value);   /* the same for "<prefix><key>" */
int fake_value(const FakeGame *g, uint32_t hash);                    /* 1, 0, -1 no such flag */
int fake_named_value(const FakeGame *g, const char *prefix, const char *key);
void fake_int(FakeGame *g, const char *name, int64_t value);        /* makes the Int flag "<name>" (not a Bool), or sets it */
void fake_collect(FakeGame *g, uint64_t key);
int fake_log_index(const FakeGame *g, uint32_t hash, int value);     /* first log entry (hash, value), -1 none */
#endif
