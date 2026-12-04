/* Archipelia chest tool: the chests a hidden test can open by name (ap_chest_table.c; docs/archipelia/chest-tool.md) */
#pragma once
#include <stdint.h>

typedef struct ApChest {
    const char *name;   /* the randomizer's location name (OOTRR data/locations.json "name") */
    uint64_t hash;      /* the chest actor's placement id (its refs "hash"); the open flag is IsTreasureBoxOpen.<hash> */
    const char *folder; /* romfs Banc/<folder>, where its map files are */
    int destination;    /* the Debug tab's teleport there (host/hos_main.c oot_destinations, by index) */
    int adult;          /* the age it is opened as unless the command says otherwise: 0 the child, 1 the adult */
    float reach;        /* metres from the chest's centre Link stands at; 0 the tool's default */
} ApChest;

int ap_chest_count(void);
const ApChest *ap_chest_at(int i);   /* NULL past the last */
/* the index of the chest named text (any case) or whose placement id text is (decimal); -1 none */
int ap_chest_find(const char *text);
