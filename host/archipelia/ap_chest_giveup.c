/* Archipelia chest tool: the result when no stand point is left, from what the spots showed (see ap_chest_try.c) */
#include <stdio.h>
#include "ap_chest_run.h"

void ap_chest_give_up(ApChestRun *r) {
    char why[512], what[256];
    if (r->tried == 0)
        snprintf(what, sizeof what, "every stand point is nearer another chest than this one");
    else if (r->offered)
        snprintf(what, sizeof what, "A where the game offered Open did not open it (%d times: %d opened a chest near it, %d "
                 "played an event and changed no chest's flag)", r->offered, r->opened_near, r->no_change);
    else if (r->other && r->pushed)
        snprintf(what, sizeof what, "closed in: something at the chest offers \"%s\" and pushed Link off; Link cannot reach "
                 "its open side now", r->other_prompt);
    else if (r->other)
        snprintf(what, sizeof what, "the game offered \"%s\" there, never Open: something else is at the chest", r->other_prompt);
    else if (r->pushed)
        snprintf(what, sizeof what, "Link was pushed off and the game offered no action: the chest is walled off");
    else snprintf(what, sizeof what, "the game offered no action at any of them: the chest is not in this map or room");
    snprintf(why, sizeof why, "%s (stand points: %d tried, %d left out, Open at %d, Link pushed off at %d; the prompt read "
             "Empty or nothing at %d, something else at %d)", what, r->tried, r->skipped, r->offered, r->pushed, r->empty,
             r->other);
    ap_chest_stop(r, "failed", why);
}
