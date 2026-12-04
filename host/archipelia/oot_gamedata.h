/* Archipelia: game-data helpers defined in host/hos_main.c */
#pragma once
#include <stddef.h>
#include <stdint.h>
#include "../hos.h"
#ifndef OOT_GAMEDATA_SLOT
#define OOT_GAMEDATA_SLOT 0x84c9e180ULL
#define OOT_EVENTMGR_SLOT 0x84c9e090ULL
#endif
uint64_t oot_singleton(Ctx *c, uint64_t slot);            /* 0 when not loaded */
uint32_t oot_murmur3(const char *text);                    /* == OOTRR murmur3_32(name, 0) */
uint64_t oot_gd_bool(Ctx *c, uint64_t mgr, uint32_t hash); /* entry address (24 bytes, value byte at +22), 0 none */
uint64_t oot_gd_int(Ctx *c, uint64_t mgr, uint32_t hash);  /* entry address (0x28 bytes, value u32 at +0x1c), 0 none */
int oot_gd_set(Ctx *c, uint64_t mgr, uint32_t hash, uint32_t value, int is_bool); /* game's setter; 1 called */
int oot_save_loaded(Ctx *c);                                /* 1 once a save is loaded (not on the title or the file select) */
int oot_gamedata_bool(Ctx *c, uint32_t hash, int *value);
int oot_gamedata_string(Ctx *c, uint32_t hash, char *buf, size_t size);   /* "" and 0 when there is none */
struct ApGameData;
void ap_gamedata_oot(Ctx *c, struct ApGameData *out);     /* ap_gamedata_oot.c: the real table for this tick */
