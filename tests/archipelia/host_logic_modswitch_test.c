/* Archipelia host logic test: the mod switch on a fake file system. */
#include "host_logic_test.h"
#include "ap_modswitch.h"

/* the mod switch on a fake file system */
static char names[8][64];
static int n_names;
static char renames[16][160];
static int n_renames, removed;
static void each_add(void *ctx, const char *name) { (void)ctx; (void)name; }
static int f_list(void *u, const char *dir, void (*each)(void *, const char *), void *ctx) {
    (void)u, (void)dir;
    for (int i = 0; i < n_names; i++) each(ctx, names[i]);
    return 1;
}
static int f_rename(void *u, const char *from, const char *to) {
    (void)u;
    snprintf(renames[n_renames++], sizeof renames[0], "%s>%s", strrchr(from, '/') ? strrchr(from, '/') + 1 : from, strrchr(to, '/') ? strrchr(to, '/') + 1 : to);
    return 1;
}
static int f_remove(void *u, const char *p) { (void)u, (void)p; removed++; return 1; }
static int f_read(void *u, const char *p, char *buf, size_t cap) {
    (void)u, (void)p;
    const char *text = "~Archipelia 0123456789ab\n";
    if (strlen(text) + 1 > cap) return -1;
    memcpy(buf, text, strlen(text) + 1);
    return (int)strlen(text);
}
static void f_log(void *u, const char *t) { (void)u, (void)t; }
static int has_rename(const char *r) {
    for (int i = 0; i < n_renames; i++) if (!strcmp(renames[i], r)) return 1;
    return 0;
}

void test_modswitch(void) {
    (void)each_add;
    snprintf(names[0], 64, "~Randomizer abc"), snprintf(names[1], 64, "~Archipelia ffffffffffff");
    snprintf(names[2], 64, "-~Archipelia 0123456789ab"), snprintf(names[3], 64, "OtherMod");
    n_names = 4;
    ApFs fs = {NULL, f_list, f_rename, f_remove, f_read, f_log};
    const int n = ap_modswitch_apply(&fs, "game", "game/mods");
    CHECK(n == 3);
    CHECK(has_rename("~Randomizer abc>-~Randomizer abc"));
    CHECK(has_rename("~Archipelia ffffffffffff>-~Archipelia ffffffffffff"));
    CHECK(has_rename("-~Archipelia 0123456789ab>~Archipelia 0123456789ab"));
    CHECK(removed == 1);

    // a build that was cut off is turned off at any start; a name already taken gets one more "-"; other mods stay
    snprintf(names[0], 64, "Archipelia 44340d6d4647"), snprintf(names[1], 64, "~Archipelia 0123456789ab");
    snprintf(names[2], 64, "Archipelia ffffffffffff"), snprintf(names[3], 64, "-Archipelia ffffffffffff");
    snprintf(names[4], 64, "Archipelia textures");
    n_names = 5, n_renames = 0;
    CHECK(ap_modswitch_unfinished(&fs, "game/mods") == 2);
    CHECK(has_rename("Archipelia 44340d6d4647>-Archipelia 44340d6d4647"));
    CHECK(has_rename("Archipelia ffffffffffff>--Archipelia ffffffffffff"));
}
