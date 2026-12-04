/* Archipelia chest tool: an ask, from the "!chest" line to the chest found in the player's own RomFS (ap_chest_ask.c) */
#pragma once
#include <stdint.h>
#include "../hos.h"
#include "ap_chest_romfs.h"
#include "ap_chest_table.h"

typedef struct ApChestAsk {
    const ApChest *chest;
    int adult;          /* the age it is opened as */
    char banc[96];      /* the map the teleport reaches for that age */
    ApChestPlace place; /* (its Rotate in radians; the chests near it) */
    float front[2];     /* its front on the ground (ap_chest_stand.h ap_chest_front) */
    uint32_t flag;      /* IsTreasureBoxOpen.<hash> */
    uint32_t near_flag[AP_CHEST_NEAR_MAX];   /* the same flag of each chest near it (place.near) */
} ApChestAsk;

/* the ask "!chest" left (the row + 1, | the age << 16: 0 the row's, 1 the child, 2 the adult), taken; 0 none */
int ap_chest_ask_take(void);
/* The ask resolved on the game's thread: 1 with the "found" line logged, 0 with the "refused" line logged */
int ap_chest_ask_load(Ctx *c, int ask, ApChestAsk *out);
