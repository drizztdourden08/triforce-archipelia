/* Archipelia chest tool: the chest table. Identifiers only: each row is a location name and its chest's placement id as
   OOTRR's data/locations.json gives them (pinned commit, docs/archipelia/ootrr-pin.md), the map folder and a teleport. Where
   the chest stands and which way it faces are read from the player's own RomFS at run time (ap_chest_romfs.c).
   Adding a chest: docs/archipelia/chest-tool.md. */
#include "ap_chest_table.h"
#include <ctype.h>
#include <stdlib.h>

enum { KOKIRI_FOREST = 0, GORON_CITY = 11, GERUDO_VALLEY = 15, DEKU_TREE = 19 };   /* (oot_destinations' order) */

static const ApChest chests[] = {
    {"KF Midos Top Left Chest", 12786193094758345086ULL, "KokiriForest", KOKIRI_FOREST, 0, 0},
    {"KF Midos Top Right Chest", 4555665598794293658ULL, "KokiriForest", KOKIRI_FOREST, 0, 0},
    {"KF Midos Bottom Left Chest", 10831981390482426294ULL, "KokiriForest", KOKIRI_FOREST, 0, 0},
    {"KF Midos Bottom Right Chest", 9725242744547055868ULL, "KokiriForest", KOKIRI_FOREST, 0, 0},
    {"KF Kokiri Sword Chest", 16757992849254467386ULL, "KokiriForest", KOKIRI_FOREST, 0, 0},
    {"Deku Tree Map Chest", 8579518566955184384ULL, "InsideTheDekuTree", DEKU_TREE, 0, 0},
    {"GV Chest", 13612880783193811229ULL, "GerudoValley", GERUDO_VALLEY, 1, 0},
    {"GC Maze Left Chest", 4402942101476009858ULL, "GoronCity", GORON_CITY, 1, 0},
};

int ap_chest_count(void) { return (int)(sizeof chests / sizeof chests[0]); }

const ApChest *ap_chest_at(int i) { return i >= 0 && i < ap_chest_count() ? &chests[i] : NULL; }

static int same_name(const char *a, const char *b) {
    for (; *a && *b; a++, b++)
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    return !*a && !*b;
}

int ap_chest_find(const char *text) {
    char *end = NULL;
    const unsigned long long id = isdigit((unsigned char)text[0]) ? strtoull(text, &end, 10) : 0;
    for (int i = 0; i < ap_chest_count(); i++)
        if (same_name(chests[i].name, text) || (id && end && !*end && chests[i].hash == id)) return i;
    return -1;
}
