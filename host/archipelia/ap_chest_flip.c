/* Archipelia chest tool: a flag gone from false to true (see ap_chest_flip.h) */
#include "ap_chest_flip.h"

int ap_chest_flip_first(const int *before, const int *now, int n) {
    for (int i = 0; i < n; i++)
        if (before[i] == 0 && now[i] == 1) return i;
    return -1;
}
