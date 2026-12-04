/* Archipelia flag tool: the "!flag" arguments read (host/archipelia/ap_flag_parse.h), plain logic. Prints "flag parse ok"
   when every check held. */
#include <stdio.h>
#include <string.h>
#include "ap_flag_parse.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static const char *parse(const char *args, const char *key, char *name, int *v) { return ap_flag_parse(args, key, name, 160, v); }

int main(void) {
    char name[160];
    int v = -1;
    CHECK(!parse("OOTRR.AP.Busy 1", NULL, name, &v) && !strcmp(name, "OOTRR.AP.Busy") && v == 1);
    CHECK(!parse("  Some.Flag 0\r\n", NULL, name, &v) && !strcmp(name, "Some.Flag") && v == 0);
    CHECK(!parse("goal", "0123456789ab", name, &v) && !strcmp(name, "OOTRR.Goal.0123456789ab") && v == 1);
    CHECK(!parse("goal 0", "0123456789ab", name, &v) && v == 0);
    CHECK(parse("goal", "", name, &v) && parse("goal", NULL, name, &v));   /* no seed key yet */
    CHECK(parse("", "k", name, &v));
    CHECK(parse("Some.Flag", "k", name, &v));        /* a value is needed for a name */
    CHECK(parse("Some.Flag 2", "k", name, &v));
    CHECK(parse("Some.Flag yes", "k", name, &v));
    CHECK(parse("goalx 1", "k", name, &v) == NULL && !strcmp(name, "goalx"));   /* only "goal" itself resolves */
    char big[300];
    memset(big, 'a', sizeof big - 3), strcpy(big + sizeof big - 3, " 1");
    CHECK(parse(big, "k", name, &v));
    if (!failed) printf("flag parse ok\n");
    return failed != 0;
}
