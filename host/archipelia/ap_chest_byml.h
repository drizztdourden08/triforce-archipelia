/* Archipelia chest tool: actors in a map file (BYML), found by their 64-bit placement id or by their place */
#pragma once
#include <stddef.h>
#include <stdint.h>

typedef struct ApChestActor {
    uint64_t hash;                   /* its placement id (Hash) */
    float translate[3], rotate[3];   /* (the file's units: metres, and radians or degrees; zeros when it has no Rotate) */
    int room;                        /* Dynamic.DefaultDungeonRoomIndex (a dungeon's room); -1 when it has none */
    char gyaml[64];                  /* its kind, Obj_TBox_A_01 and the like; "?" when it has none */
} ApChestActor;

/* In the map file d (n bytes of BYML, either byte order: a root dictionary with Actors, a list of dictionaries with Hash,
   Gyaml, Translate, Rotate and Dynamic), the actor whose Hash is hash: 1 found, 0 not in this file (or it has no
   Translate), -1 not a map file */
int ap_chest_byml_place(const uint8_t *d, size_t n, uint64_t hash, ApChestActor *out);

/* The chests (Gyaml Obj_TBox...) of the map file other than skip whose Translate is within radius metres of centre on the
   ground and 2 m of it in height, at most cap of them into out: their count, -1 not a map file */
int ap_chest_byml_chests(const uint8_t *d, size_t n, uint64_t skip, const float centre[3], float radius, ApChestActor *out,
                         int cap);

/* The actor hash's Dynamic.key: the type of that value (0xd0 is a bool, whose value sits in the entry's own word), the
   offset of the Dynamic dictionary into *dyn and of the value's word into *word. 0 when the actor, its Dynamic or the key is
   not there, -1 not a map file */
int ap_chest_byml_dynamic(const uint8_t *d, size_t n, uint64_t hash, const char *key, size_t *dyn, size_t *word);
