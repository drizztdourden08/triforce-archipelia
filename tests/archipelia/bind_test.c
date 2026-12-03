/* Archipelia: a save file's binding to a room (host/archipelia/ap_bind.h, ap_bindgate.c) on a fake file. No game, no
   windows.h. Prints "bind ok" when every check held. */
#include <stdio.h>
#include <string.h>
#include "ap_bindgate.h"

static int failed;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failed++; } } while (0)

static const char SEED[] = "0123456789ab";
static const char OTHER[] = "ba9876543210";

typedef struct FakeFile { char text[1024]; int exists, writes; } FakeFile;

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
    f->exists = 1;
    f->writes++;
    return 1;
}

static void gate(ApBindGate *g, FakeFile *f, int had_save) {
    ApBindIo io = {f, fake_read, fake_write};
    ap_bindgate_init(g, &io, had_save);
}

static void rule(void) {
    ApBinding b;
    memset(&b, 0, sizeof b);
    CHECK(ap_bind_verdict(&b, 1, 0, SEED) == AP_BIND_FREE);       /* no room: every file */
    CHECK(ap_bind_verdict(&b, 0, 1, SEED) == AP_BIND_FREE);       /* no save: free, bound on first use */
    CHECK(ap_bind_verdict(&b, 1, 1, SEED) == AP_BIND_PROGRESS);   /* saves made outside any room */
    ap_bind_set(&b, SEED, "Link", "OOTRR", "Lobby\tone");
    CHECK(!strcmp(b.room, "Lobby one"));                          /* (no control character kept) */
    CHECK(ap_bind_verdict(&b, 1, 1, SEED) == AP_BIND_OURS);
    CHECK(ap_bind_verdict(&b, 1, 1, OTHER) == AP_BIND_OTHER);
    CHECK(ap_bind_verdict(&b, 1, 1, "") == AP_BIND_FREE);         /* seed not known yet: the host decides */
    char text[512];
    ApBinding back;
    CHECK(ap_bind_format(&b, text, sizeof text) > 0);
    CHECK(ap_bind_parse(text, &back) && ap_bind_same(&b, &back));
    CHECK(!ap_bind_parse("seed=../../x\nslot=Link\n", &back) && !back.seed[0]);   /* a seed that is no seed key: unbound */
    ap_bind_set(&b, OTHER, NULL, NULL, NULL);
    CHECK(!strcmp(b.seed, OTHER) && !b.slot[0]);                  /* another seed: its labels go */
}

static void gates(void) {
    ApBindGate g;
    FakeFile f;
    ApBinding label;
    memset(&label, 0, sizeof label);
    ap_bind_set(&label, NULL, "Link", "OOTRR", "Room");

    memset(&f, 0, sizeof f);                                      /* an empty file: bound on its first use */
    gate(&g, &f, 0);
    CHECK(ap_bindgate_check(&g, SEED, 0, &label) && f.writes == 1 && strstr(f.text, "seed=0123456789ab"));
    CHECK(ap_bindgate_check(&g, SEED, 1, &label) && f.writes == 1);   /* (written once) */
    CHECK(!ap_bindgate_check(&g, OTHER, 0, NULL) && g.verdict == AP_BIND_OTHER && g.why[0]);   /* bound now: not another's */

    memset(&f, 0, sizeof f);                                      /* a vanilla file with saves: refused, never bound */
    gate(&g, &f, 1);
    CHECK(!ap_bindgate_check(&g, SEED, 0, &label) && g.verdict == AP_BIND_PROGRESS && !f.exists);

    memset(&f, 0, sizeof f);                                      /* saves that carry this seed's own flag: adopted */
    gate(&g, &f, 1);
    CHECK(ap_bindgate_check(&g, SEED, 1, &label) && f.exists && strstr(f.text, "slot=Link"));

    memset(&f, 0, sizeof f);                                      /* another seed's file */
    snprintf(f.text, sizeof f.text, "seed=%s\nslot=Zelda\n", OTHER);
    f.exists = 1;
    gate(&g, &f, 1);
    CHECK(!ap_bindgate_check(&g, SEED, 1, &label) && g.verdict == AP_BIND_OTHER && strstr(g.why, OTHER));
    CHECK(ap_bindgate_check(&g, OTHER, 1, NULL) && f.writes == 0);   /* its own seed: playable, unchanged */

    memset(&f, 0, sizeof f);                                      /* another seed's file with no save left: bound again */
    snprintf(f.text, sizeof f.text, "seed=%s\n", OTHER);
    f.exists = 1;
    gate(&g, &f, 0);
    CHECK(ap_bindgate_check(&g, SEED, 0, NULL) && strstr(f.text, SEED));

    CHECK(ap_bindgate_check(NULL, SEED, 0, NULL));                /* no gate (no file known): everything passes */
}

int main(void) {
    rule();
    gates();
    if (failed) return 1;
    printf("bind ok\n");
    return 0;
}
