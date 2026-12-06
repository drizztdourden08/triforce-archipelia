/* Archipelia: each save's seed and the saves a room may use (host/archipelia/ap_slotbind.h, ap_slotgate.c, asked by
   ap_bindgate.c) on fake files. No game, no windows.h. Prints "slot ok" when every check held. */
#include <stdio.h>
#include <string.h>
#include "ap_slotgate.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static const char SEED[] = "0123456789ab";
static const char OTHER[] = "ba9876543210";

typedef struct FakeFile { char text[4096]; int exists, writes; } FakeFile;

static int fake_read(void *user, char *buf, size_t cap) {
    FakeFile *f = (FakeFile *)user;
    if (!f->exists) return -1;
    size_t n = strlen(f->text);
    if (n > cap) n = cap;
    memcpy(buf, f->text, n);
    return (int)n;
}
static int fake_write(void *user, const char *text) {
    FakeFile *f = (FakeFile *)user;
    snprintf(f->text, sizeof f->text, "%s", text);
    f->exists = 1, f->writes++;
    return 1;
}

static void format_round_trip(void) {
    ApSlotSeeds s, back;
    memset(&s, 0, sizeof s);
    CHECK(ap_slots_set(&s, 3, SEED, "test 4") && !ap_slots_set(&s, 3, SEED, "test 4"));
    CHECK(ap_slots_set(&s, 11, OTHER, "") && !ap_slots_set(&s, 12, SEED, "x"));
    char text[2048];
    CHECK(ap_slots_format(&s, text, sizeof text) > 0 && strstr(text, "slot_03=0123456789ab test 4\n") && strstr(text, "slot_11=ba9876543210\n"));
    ap_slots_parse(text, &back);
    CHECK(!memcmp(&s, &back, sizeof s));
    ap_slots_parse("slot_04=zz\nslot_05=0123456789abX\nslot_99=0123456789ab\nslot_06=0123456789ab\r\n", &back);
    CHECK(!back.slot[4].seed[0] && !back.slot[5].seed[0] && !strcmp(back.slot[6].seed, SEED));
    CHECK(ap_slot_verdict(&back.slot[6], 0, SEED) == AP_BIND_FREE && ap_slot_verdict(&back.slot[6], 1, "") == AP_BIND_FREE);
    CHECK(ap_slot_verdict(&back.slot[6], 1, SEED) == AP_BIND_OURS && ap_slot_verdict(&back.slot[6], 1, OTHER) == AP_BIND_OTHER);
    CHECK(ap_slot_verdict(&back.slot[4], 1, SEED) == AP_BIND_PROGRESS);
}

static void gate(void) {
    FakeFile f = {"slot_02=ba9876543210 old room\nslot_05=0123456789ab test 4\n", 1, 0};
    ApBindIo io = {&f, fake_read, fake_write};
    ApSlotGate g;
    ap_slotgate_init(&g, &io);
    char why[256];
    ap_slotgate_play(&g, 0);
    ap_slotgate_opened(&g, 2), ap_slotgate_play(&g, 1);   /* another seed's save loaded: refused, writes keep its seed */
    CHECK(ap_slotgate_slot(&g) == 2 && ap_slotgate_check(&g, SEED, 0, "test 4", why, sizeof why) == AP_BIND_OTHER && strstr(why, OTHER));
    ap_slotgate_wrote(&g, 7);
    CHECK(strstr(f.text, "slot_07=ba9876543210 old room"));
    ap_slotgate_play(&g, 0), ap_slotgate_wrote(&g, 7);   /* at the title: no play's */
    CHECK(!strstr(f.text, "slot_07="));
    ap_slotgate_opened(&g, 5), ap_slotgate_play(&g, 1);   /* this seed's save */
    CHECK(ap_slotgate_check(&g, SEED, 0, "test 4", why, sizeof why) == AP_BIND_OURS && !why[0]);
    ap_slotgate_wrote(&g, 8);
    CHECK(strstr(f.text, "slot_08=0123456789ab test 4"));
    ap_slotgate_opened(&g, 9), ap_slotgate_play(&g, 1);   /* the pause menu's Load: an unrecorded save, not linked */
    CHECK(ap_slotgate_check(&g, SEED, 0, "test 4", why, sizeof why) == AP_BIND_PROGRESS && why[0]);
    CHECK(ap_slotgate_check(&g, SEED, 1, "test 4", why, sizeof why) == AP_BIND_OURS && strstr(f.text, "slot_09=0123456789ab"));
    ap_slotgate_play(&g, 0), ap_slotgate_play(&g, 1);   /* a new game: the run's */
    CHECK(ap_slotgate_slot(&g) == -1 && ap_slotgate_check(&g, SEED, 0, "test 4", why, sizeof why) == AP_BIND_OURS);
}

static void file_gate_asks(void) {
    FakeFile bound = {"seed=0123456789ab\n", 1, 0}, slots = {"", 0, 0};
    ApBindIo bio = {&bound, fake_read, fake_write}, sio = {&slots, fake_read, fake_write};
    ApBindGate b;
    ApSlotGate g;
    ap_bindgate_init(&b, &bio, 1);
    ap_slotgate_init(&g, &sio);
    b.slots = &g;
    ap_slotgate_opened(&g, 0), ap_slotgate_play(&g, 1);   /* the room's file, a save made before slots were recorded */
    CHECK(!ap_bindgate_check(&b, SEED, 0, NULL) && b.verdict == AP_BIND_PROGRESS && b.why[0]);
    CHECK(ap_bindgate_check(&b, SEED, 1, NULL) && b.verdict == AP_BIND_OURS && !b.why[0]);
}

/* I-79: a file last bound to another seed, played in this seed's room: its old saves stay refused, a new game is the room's,
   the file is bound to the room again, and the new game's first save (written before the check) takes this seed */
static void new_game_in_another_seeds_file(void) {
    FakeFile bound = {"seed=ba9876543210\nslot=Link\nroom=test 3\n", 1, 0}, slots = {"", 0, 0};
    ApBindIo bio = {&bound, fake_read, fake_write}, sio = {&slots, fake_read, fake_write};
    ApBindGate b;
    ApSlotGate g;
    ApBinding label;
    memset(&label, 0, sizeof label);
    ap_bind_set(&label, NULL, "Link", "OOTRR", "room 4");
    ap_bindgate_init(&b, &bio, 1);
    ap_slotgate_init(&g, &sio);
    b.slots = &g;
    ap_slotgate_opened(&g, 1), ap_slotgate_play(&g, 1);   /* an old save of the other seed, unrecorded: refused, file kept */
    CHECK(!ap_bindgate_check(&b, SEED, 0, &label) && b.verdict == AP_BIND_PROGRESS && strstr(bound.text, OTHER));
    ap_slotgate_play(&g, 0), ap_slotgate_play(&g, 0), ap_slotgate_play(&g, 1);   /* back to the title, then a new game */
    ap_slotgate_wrote(&g, 2);                                                     /* (it saves before the first check) */
    CHECK(ap_bindgate_check(&b, SEED, 0, &label) && b.verdict == AP_BIND_OURS && !b.why[0]);
    CHECK(strstr(bound.text, "seed=0123456789ab") && strstr(bound.text, "room=room 4"));
    CHECK(strstr(slots.text, "slot_02=0123456789ab room 4"));
    ApBindGate alone;   /* no slot gate: the file's own binding still refuses */
    FakeFile old = {"seed=ba9876543210\n", 1, 0};
    ApBindIo oio = {&old, fake_read, fake_write};
    ap_bindgate_init(&alone, &oio, 1);
    CHECK(!ap_bindgate_check(&alone, SEED, 0, &label) && alone.verdict == AP_BIND_OTHER && old.writes == 0);
}

/* I-94: the game read the loaded save's file again after the play took it; at the title that read must not judge the next new game */
static void new_game_after_foreign_load(void) {
    FakeFile slots = {"slot_01=ba9876543210 old room\n", 1, 0};
    ApBindIo sio = {&slots, fake_read, fake_write};
    ApSlotGate g;
    char why[256];
    ap_slotgate_init(&g, &sio);
    ap_slotgate_opened(&g, 1), ap_slotgate_play(&g, 1);
    CHECK(ap_slotgate_check(&g, SEED, 0, "room 4", why, sizeof why) == AP_BIND_OTHER && why[0]);
    ap_slotgate_opened(&g, 1);                           /* (a second read, after the play took the first) */
    ap_slotgate_play(&g, 0), ap_slotgate_play(&g, 1);   /* back to the title, then a new game */
    CHECK(ap_slotgate_new_game(&g) && ap_slotgate_slot(&g) == -1);
    ap_slotgate_wrote(&g, 2);
    CHECK(ap_slotgate_check(&g, SEED, 0, "room 4", why, sizeof why) == AP_BIND_OURS && !why[0]);
    CHECK(strstr(slots.text, "slot_02=0123456789ab room 4"));
}

/* I-79: the title's save list and the host's gate share one rule for a file's own verdict */
static void picker_rule_matches_gate(void) {
    ApBinding other, none;
    memset(&other, 0, sizeof other), memset(&none, 0, sizeof none);
    ap_bind_set(&other, OTHER, NULL, NULL, NULL);
    const int bound_other = ap_bind_verdict(&other, 1, 1, SEED), unbound = ap_bind_verdict(&none, 1, 1, SEED);
    CHECK(ap_file_refused(bound_other, 0, 0) && ap_file_refused(unbound, 0, 0));    /* no per-save records: the old rule */
    CHECK(!ap_file_refused(bound_other, 0, 1) && !ap_file_refused(unbound, 0, 1));  /* records: the save in play decides */
    CHECK(!ap_file_refused(unbound, 1, 0));   /* an unbound file whose save carries the seed's flag, as before */
    ApBindGate b;   /* the gate answers as the rule does */
    FakeFile bound = {"seed=ba9876543210\n", 1, 0}, slots = {"", 0, 0};
    ApBindIo bio = {&bound, fake_read, fake_write}, sio = {&slots, fake_read, fake_write};
    ApSlotGate g;
    ap_bindgate_init(&b, &bio, 1);
    CHECK(!ap_bindgate_check(&b, SEED, 0, NULL) && ap_file_refused(b.verdict, 0, 0));
    ap_slotgate_init(&g, &sio);
    b.slots = &g;
    ap_slotgate_play(&g, 1);
    CHECK(ap_slotgate_new_game(&g) && ap_bindgate_check(&b, SEED, 0, NULL));
}

int main(void) {
    format_round_trip();
    gate();
    file_gate_asks();
    new_game_in_another_seeds_file();
    new_game_after_foreign_load();
    picker_rule_matches_gate();
    if (!failed) printf("slot ok\n");
    return failed != 0;
}
