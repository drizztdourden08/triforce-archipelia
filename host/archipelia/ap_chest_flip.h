/* Archipelia chest tool: which chest's flag went from false to true (a chest other than the target opened). Plain logic. */
#pragma once

/* the first of n chests whose flag was 0 and is now 1; -1 none. A flag the game data lacks reads -1 and never counts. */
int ap_chest_flip_first(const int *before, const int *now, int n);
