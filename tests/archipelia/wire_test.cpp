/* Archipelia: host/archipelia/ap_wire.h compiled as C++. Prints "wire cpp ok". */
#include <stdio.h>
#include <string.h>
#include "ap_wire.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

int main(void) {
    char out[AP_WIRE_LINE_MAX + 16];
    const char *f[3] = {"a", "", "ccc"};
    size_t n = ap_wire_format(out, sizeof out, 'L', 3, f);
    CHECK(n == strlen("L\ta\t\tccc\n") && !strcmp(out, "L\ta\t\tccc\n"));
    out[n - 1] = 0;   /* without its '\n' */
    ApWireLine w;
    CHECK(ap_wire_split(out, &w) && w.kind == 'L' && w.n == 3);
    CHECK(!strcmp(w.field[0], "a") && !strcmp(w.field[1], "") && !strcmp(w.field[2], "ccc"));
    char bare[] = "E";
    CHECK(ap_wire_split(bare, &w) && w.kind == 'E' && w.n == 0);
    char one[] = "P\t1";
    CHECK(ap_wire_split(one, &w) && w.n == 1 && !strcmp(w.field[0], "1"));
    char empty[] = "";
    CHECK(!ap_wire_split(empty, &w));
    char notab[] = "Lx";
    CHECK(!ap_wire_split(notab, &w));
    char many[] = "L\t1\t2\t3\t4\t5\t6\t7\t8\t9";
    CHECK(!ap_wire_split(many, &w));
    char eight[] = "L\t1\t2\t3\t4\t5\t6\t7\t8";
    CHECK(ap_wire_split(eight, &w) && w.n == 8);
    char nl[] = "L\ta\nb";
    CHECK(!ap_wire_split(nl, &w));
    const char *bad_tab[1] = {"a\tb"}, *bad_nl[1] = {"a\nb"}, *bad_null[1] = {NULL};
    CHECK(ap_wire_format(out, sizeof out, 'I', 1, bad_tab) == 0);
    CHECK(ap_wire_format(out, sizeof out, 'I', 1, bad_nl) == 0);
    CHECK(ap_wire_format(out, sizeof out, 'I', 1, bad_null) == 0);
    /* the 4096 limit counts the '\n' */
    static char big[AP_WIRE_LINE_MAX + 8];
    memset(big, 'x', sizeof big - 1), big[sizeof big - 1] = 0;
    big[AP_WIRE_LINE_MAX - 3] = 0;   /* kind + '\t' + field + '\n' = 4096 */
    const char *fit[1] = {big};
    static char wide[AP_WIRE_LINE_MAX + 16];
    CHECK(ap_wire_format(wide, sizeof wide, 'I', 1, fit) == AP_WIRE_LINE_MAX);
    big[AP_WIRE_LINE_MAX - 3] = 'x', big[AP_WIRE_LINE_MAX - 2] = 0;
    CHECK(ap_wire_format(wide, sizeof wide, 'I', 1, fit) == 0);
    CHECK(ap_wire_format(out, 3, 'L', 1, f) == 0);   /* no room */
    if (failed) return 1;
    printf("wire cpp ok\n");
    return 0;
}
