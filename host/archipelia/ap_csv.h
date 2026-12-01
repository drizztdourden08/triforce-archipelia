/* Archipelia: comma separated lists in a wire field (header only) */
#pragma once
#include <string.h>

/* the next item of a list cut in place; NULL when none is left. *cursor starts at the list's first byte. Empty items
   are skipped, so an empty field is an empty list. */
static inline char *ap_csv_next(char **cursor) {
    char *p = *cursor;
    while (p && *p == ',') p++;
    if (!p || !*p) return *cursor = NULL;
    char *item = p;
    while (*p && *p != ',') p++;
    if (*p) *p++ = 0;
    *cursor = p;
    return item;
}
