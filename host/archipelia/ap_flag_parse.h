/* Archipelia flag tool: the "!flag" arguments read (docs/archipelia/flag-tool.md). Plain logic: no game, no clock. */
#pragma once
#include <stddef.h>

/* "<bool name> <0|1>" or "goal" ("goal" alone is 1, "goal <0|1>" works too), `seed_key` the run's: NULL and `name` and `v`
   filled when it reads, else the reason. "goal" is "OOTRR.Goal.<seed_key>". */
const char *ap_flag_parse(const char *args, const char *seed_key, char *name, size_t cap, int *v);
