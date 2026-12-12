/* Archipelia: the game-access table the host logic uses (the real game, or a test's fake) */
#pragma once
#include <stdint.h>
typedef struct ApGameData {
    void *self;
    int (*ready)(void *self);                          /* 1: GameDataMgr loaded and Sequence_IsLoadingBanc false */
    int (*get_bool)(void *self, uint32_t hash);        /* 1, 0, -1 no such flag */
    int (*set_bool)(void *self, uint32_t hash, int v); /* 1 when the game's setter ran */
    int64_t (*get_int)(void *self, uint32_t hash);     /* value, INT64_MIN no such Int */
    int (*set_int)(void *self, uint32_t hash, int32_t v);
    int (*collected)(void *self, uint64_t object_key); /* 1, 0, -1 table unreadable */
    int (*event_playing)(void *self);                  /* EventMgr +104 non-zero */
    int (*kill_link)(void *self);                      /* Link's live life set to 0: 1 done, 0 no Link in play right now */
} ApGameData;
#define AP_HASH_LIFE 0x31ab5580u
#define AP_HASH_LOADING_BANC 0xef2b60c2u
