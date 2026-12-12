/* Archipelia: a `remove` maps and compasses seed holds none (ap_mapcompass.h), its setting read from the seed mod that is
   on (ap_seedopts.h). Fake game and fake file system. Prints "mapcompass ok" when every check held. */
#include <stdio.h>
#include <string.h>
#include "fake_gamedata.h"
#include "ap_mapcompass.h"
#include "ap_names.h"
#include "ap_seedopts.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)
#define S_NS 1000000000LL

static const char *mods[4];        /* the mods folder's names */
static const char *settings_text;  /* the on seed's ootrr/settings.json, NULL: no such file */
static char read_path[512];

static int f_list(void *u, const char *dir, void (*each)(void *, const char *), void *ctx) {
    (void)u, (void)dir;
    for (int i = 0; i < 4 && mods[i]; i++) each(ctx, mods[i]);
    return 1;
}
static int f_rename(void *u, const char *a, const char *b) { (void)u, (void)a, (void)b; return 0; }
static int f_remove(void *u, const char *p) { (void)u, (void)p; return 0; }
static int f_read(void *u, const char *path, char *buf, size_t cap) {
    (void)u;
    snprintf(read_path, sizeof read_path, "%s", path);
    if (!settings_text || strlen(settings_text) > cap) return -1;
    memcpy(buf, settings_text, strlen(settings_text));
    return (int)strlen(settings_text);
}
static const ApFs fs = {NULL, f_list, f_rename, f_remove, f_read, NULL};

static FakeGame game;
static ApGameData gd;

/* every map and compass flag made and set, as OOTRR's start module leaves them */
static void granted(void) {
    char name[96];
    fake_init(&game, &gd);
    game.ready = 1;
    for (int i = 0; i < AP_MAPCOMPASS_FLAGS; i++) fake_flag(&game, oot_murmur3(ap_mapcompass_flag(i, name, sizeof name)), 1);
    fake_named(&game, "DungeonInfo.ForestTemple.", "SmallKeyNum", 0);   /* (not a map or compass flag: left alone) */
    fake_named(&game, "DungeonInfo.ForestTemple.", "IsGetBossKey", 1);
}

static int set_count(void) {
    char name[96];
    int n = 0;
    for (int i = 0; i < AP_MAPCOMPASS_FLAGS; i++) n += fake_value(&game, oot_murmur3(ap_mapcompass_flag(i, name, sizeof name))) == 1;
    return n;
}

static void test_parse(void) {
    char v[32];
    CHECK(ap_seedopts_parse("{\n  \"shuffle_mapcompass\": \"remove\",\n  \"x\": 1\n}", "shuffle_mapcompass", v, sizeof v) == 1);
    CHECK(!strcmp(v, "remove"));
    CHECK(ap_seedopts_parse("{\"list\":[\"shuffle_mapcompass\"],\"shuffle_mapcompass\":\"startwith\"}", "shuffle_mapcompass", v, sizeof v) == 1);
    CHECK(!strcmp(v, "startwith"));
    CHECK(ap_seedopts_parse("{\"shuffle_smallkeys\":\"remove\"}", "shuffle_mapcompass", v, sizeof v) == 0);   /* the default */
    CHECK(ap_seedopts_parse("{\"shuffle_mapcompass\": 3}", "shuffle_mapcompass", v, sizeof v) == 0);
    CHECK(ap_seedopts_parse_on("{\"list\":[\"faster_blocks\"],\"faster_blocks\": true}", "faster_blocks") == 1);
    CHECK(ap_seedopts_parse_on("{\"faster_blocks\": false}", "faster_blocks") == 0);
    CHECK(ap_seedopts_parse_on("{\"faster_chests\": true}", "faster_blocks") == 0);   /* the default */
}

static void test_value(void) {
    char v[32];
    mods[0] = "-~Archipelia 0123456789ab", mods[1] = "OtherMod", mods[2] = NULL;
    settings_text = "{\"shuffle_mapcompass\":\"remove\"}";
    CHECK(ap_seedopts_value(&fs, "game/mods", "shuffle_mapcompass", v, sizeof v) == -1);   /* an off seed is no seed */
    mods[2] = "~Archipelia 85319976038a";
    CHECK(ap_seedopts_value(&fs, "game/mods", "shuffle_mapcompass", v, sizeof v) == 1 && !strcmp(v, "remove"));
    CHECK(!strcmp(read_path, "game/mods/~Archipelia 85319976038a/ootrr/settings.json"));
    mods[2] = "~Randomizer ABCD2345";
    settings_text = NULL;
    CHECK(ap_seedopts_value(&fs, "game/mods", "shuffle_mapcompass", v, sizeof v) == -2);
}

/* the running seed: a save with all twenty map and compass bits (and the two IsGet ones) loses them on load */
static void test_remove_clears(void) {
    mods[0] = "~Archipelia 85319976038a", mods[1] = NULL;
    settings_text = "{\"shuffle_mapcompass\": \"remove\"}";
    granted();
    ApMapCompass m;
    ap_mapcompass_init(&m);
    game.ready = 0;
    CHECK(ap_mapcompass_tick(&m, &gd, &fs, "mods", 1 * S_NS) == 0);   /* no save loaded: nothing read or cleared */
    CHECK(set_count() == AP_MAPCOMPASS_FLAGS);
    game.ready = 1;
    CHECK(ap_mapcompass_tick(&m, &gd, &fs, "mods", 2 * S_NS) == AP_MAPCOMPASS_FLAGS);
    CHECK(set_count() == 0);
    CHECK(fake_named_value(&game, "DungeonInfo.ForestTemple.", "IsGetBossKey") == 1);
    /* the start module of a new game sets them again: cleared at the next look */
    fake_named(&game, "DungeonInfo.WaterTemple.", "IsGetMap", 1);
    CHECK(ap_mapcompass_tick(&m, &gd, &fs, "mods", 2 * S_NS + 1) == 0);   /* (four times a second, not every frame) */
    CHECK(ap_mapcompass_tick(&m, &gd, &fs, "mods", 3 * S_NS) == 1);
    CHECK(set_count() == 0);
}

/* `startwith` and every other value keep them; so does a play with no seed mod */
static void test_other_values_keep(void) {
    static const char *texts[] = {"{\"shuffle_mapcompass\":\"startwith\"}", "{}", "{\"shuffle_mapcompass\":\"dungeon\"}"};
    mods[0] = "~Randomizer ABCD2345", mods[1] = NULL;
    for (int t = 0; t < 3; t++) {
        settings_text = texts[t];
        granted();
        ApMapCompass m;
        ap_mapcompass_init(&m);
        CHECK(ap_mapcompass_tick(&m, &gd, &fs, "mods", S_NS) == 0);
        CHECK(set_count() == AP_MAPCOMPASS_FLAGS);
    }
    mods[0] = NULL;
    granted();
    ApMapCompass m;
    ap_mapcompass_init(&m);
    CHECK(ap_mapcompass_tick(&m, &gd, &fs, "mods", S_NS) == 0 && set_count() == AP_MAPCOMPASS_FLAGS);
}

/* an Archipelago seed's settings file written after the save was loaded (the client decodes the patch): found on recheck */
static void test_late_file(void) {
    mods[0] = "~Archipelia 85319976038a", mods[1] = NULL;
    settings_text = NULL;
    granted();
    ApMapCompass m;
    ap_mapcompass_init(&m);
    CHECK(ap_mapcompass_tick(&m, &gd, &fs, "mods", S_NS) == 0 && m.removed == -1);
    settings_text = "{\"shuffle_mapcompass\":\"remove\"}";
    CHECK(ap_mapcompass_tick(&m, &gd, &fs, "mods", 2 * S_NS) == 0);   /* (not looked for again before the recheck time) */
    CHECK(ap_mapcompass_tick(&m, &gd, &fs, "mods", S_NS + AP_MAPCOMPASS_RECHECK_NS) == AP_MAPCOMPASS_FLAGS);
}

int main(void) {
    test_parse();
    test_value();
    test_remove_clears();
    test_other_values_keep();
    test_late_file();
    if (failed) return 1;
    printf("mapcompass ok\n");
    return 0;
}
