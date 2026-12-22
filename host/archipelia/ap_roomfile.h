/* Archipelia: the per-save state file (one per seed): what the server has not confirmed, goal, pause, skips, crashes. */
#pragma once
#include <stdint.h>
#include <string.h>

typedef struct ApOwedRec { int64_t id; char key[13]; } ApOwedRec;   /* a spare record taken: location id, or negative for a /send item (ap_owed.h) */
typedef struct ApRoomFile { int goal_due, paused, crashes; char delivering[13];
    int64_t *unsent; int n_unsent; char (*skipped)[13]; int n_skipped;
    ApOwedRec *owed; int n_owed; } ApRoomFile;
int ap_roomfile_load(const char *path, ApRoomFile *out); /* 1 read, 0 none (fresh) */
int ap_roomfile_save(const char *path, const ApRoomFile *in);
void ap_roomfile_free(ApRoomFile *f);

/* the list edits the logic uses; each returns 1 when the list changed */
int ap_roomfile_unsent_add(ApRoomFile *f, int64_t id);
int ap_roomfile_unsent_del(ApRoomFile *f, int64_t id);
int ap_roomfile_unsent_has(const ApRoomFile *f, int64_t id);
int ap_roomfile_skipped_add(ApRoomFile *f, const char *key);
int ap_roomfile_skipped_del(ApRoomFile *f, const char *key);
int ap_roomfile_skipped_has(const ApRoomFile *f, const char *key);

const char *ap_roomfile_owed_key(const ApRoomFile *f, int64_t id);   /* NULL none */
int ap_roomfile_owed_taken(const ApRoomFile *f, const char *key);
int ap_roomfile_owed_location(const ApRoomFile *f, const char *key);    /* 1: taken by a location's own item (id > 0) */
int ap_roomfile_owed_add(ApRoomFile *f, int64_t id, const char *key);

/* a seed key or a record key: 12 lower-case hex digits (as OOTRR's client.py KEY); keeps a key from naming a path */
static inline int ap_key_ok(const char *key) {
    if (!key || strlen(key) != 12) return 0;
    for (int i = 0; i < 12; i++)
        if (!((key[i] >= '0' && key[i] <= '9') || (key[i] >= 'a' && key[i] <= 'f'))) return 0;
    return 1;
}
