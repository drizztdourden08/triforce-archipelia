/* Archipelia: the flag names OOTRR's mod and client use, and their hashes. oot_murmur3 is host/hos_main.c's (tests bring theirs). */
#pragma once
#include <stdint.h>

uint32_t oot_murmur3(const char *text);   /* == OOTRR murmur3_32(name, 0) (host/archipelia/oot_gamedata.h) */

uint32_t ap_hash_named(const char *prefix, const char *suffix);   /* oot_murmur3(prefix + suffix) */
uint32_t ap_hash_flag(const char *token);                         /* "0x1f2e3d4c": that value; any other text: its name's hash */
#define AP_HASH_RECV(key) ap_hash_named("OOTRR.AP.Recv.", (key))
#define AP_HASH_GOT(key) ap_hash_named("OOTRR.AP.Got.", (key))
#define AP_HASH_OPEN(key) ap_hash_named("OOTRR.AP.Open.", (key))
#define AP_HASH_SEED(key) ap_hash_named("OOTRR.Seed.", (key))
#define AP_HASH_GOAL(key) ap_hash_named("OOTRR.Goal.", (key))
#define AP_HASH_PENDING oot_murmur3("OOTRR.AP.Pending")
#define AP_HASH_BUSY oot_murmur3("OOTRR.AP.Busy")
