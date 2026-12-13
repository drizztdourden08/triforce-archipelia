/* Archipelia: A on a learned song in the game's own song sheet (ZL while the ocarina waits for notes) plays that song, as if its
   notes had just been played right. nx2/oot_patches.py patch_song_sheet puts the calls at the heads of the functions named
   below; the game's side of it is in docs/archipelia/song-sheet.md.
   - hos_ap_song_sheet (f_832b4af0, the sheet's input) takes A and keeps the song's id.
   - hos_ap_song_held (f_8077d3c0, which tells the flow the buttons held) then reports none held, by the game's own path for no
     controller: the sheet is open while ZL is held, so the flow closes it itself, and undoes its pause.
   - hos_ap_song_notes (f_832b4df0, the notes read in a frame) hands the id to the game's judge of played notes, f_832b6e20, in
     place of that frame's notes. The judge asks its recogniser, f_832b7400 or f_832b7600 (an event asks for a song), and
     hos_ap_song_known answers with the id.
   - hos_ap_song_flashed (f_833d2b30): an event goes on once the staff has flashed the notes of the right song, or after 360
     frames. The sheet's song left no notes there and no flash runs, so the answer is that it is over.
     All from there on is the game's: the playback, the effect, a refusal by the place. */
#include <stdatomic.h>
#include "ap_guest.h"
#include "ap_songrule.h"
#include "ap_songtrace.h"
#include "oot_gamedata.h"

#define SELECTED_SONG 0x8566048eU      /* the GameData value the sheet keeps its selection in */
#define READ_VALUE 0x80857070ULL       /* (manager, out, hash) */
#define HELD_BUTTONS 0x8077d3c0ULL
#define JUDGE 0x832b6e20ULL
#define FROM_INPUT 0x832b2100ULL       /* f_832b4df0's return address in the per-frame input, its other caller the sheet's example */
#define NODE_MASK 0x20                 /* a hold checker's link to the buttons' mask */

enum { RESULT = 0x114, PLAYED = 0x220, KIND = 0x230, LEARNED = 0x264, MODE = 0x278, NO_NOTES = 0x27d, EXAMPLE = 0x288 };
enum { MODE_PLAY = 0, MODE_SHEET = 1 };
enum { PAD_PRESSED = 0x8, PAD_A = 1 };

static _Atomic uint64_t manager;                    /* the ocarina manager the song was chosen on */
static atomic_uint chosen = AP_SONG_NONE;           /* chosen on the sheet, not handed over yet */
static atomic_uint handing = AP_SONG_NONE;          /* what the recogniser answers, during our call of the judge only */
static atomic_int noteless;                         /* the ocarina's right song came from the sheet: the staff holds no notes */

static void drop(const char *why) {
    const uint32_t id = atomic_exchange(&chosen, AP_SONG_NONE);
    if (id != AP_SONG_NONE) ap_songtrace("song %u %s dropped: %s", id, ap_songtrace_name(id), why);
}

static uint32_t selected_song(Ctx *c) {
    const A64Fn read = a64_lookup(READ_VALUE);
    const uint64_t data = oot_singleton(c, OOT_GAMEDATA_SLOT);
    if (!read || !data) return AP_SONG_NONE;
    const Ctx saved = *c;
    const uint64_t out = (c->x[31] - 0x40) & ~0xfULL;
    recomp_store64_sp(c, out, AP_SONG_NONE);
    c->x[31] = out, c->x[0] = data, c->x[1] = out, c->x[2] = SELECTED_SONG;
    read(c);
    const uint32_t id = recomp_load32(c, out);
    *c = saved;
    return id;
}

static ApSongState state_of(Ctx *c, uint64_t mgr, uint32_t id) {
    const ApSongState s = {.kind = recomp_load32(c, mgr + KIND), .result = recomp_load32(c, mgr + RESULT), .id = id,
                           .learned = id < AP_SONG_NONE && recomp_load8(c, mgr + LEARNED + id) == 1,
                           .example = recomp_load8(c, mgr + EXAMPLE) & 1};
    return s;
}

/* f_832b4af0 (x0 the manager, x1 the pad): 1 when the frame's input is ours, and the game's part is skipped */
int hos_ap_song_sheet(Ctx *c) {
    const uint64_t mgr = c->x[0];
    if (recomp_load32(c, mgr + MODE) != MODE_SHEET) return 0;
    if (atomic_load(&chosen) != AP_SONG_NONE) return 1;   /* (the sheet is closing) */
    const int pressed = recomp_load8(c, c->x[1] + PAD_PRESSED) & PAD_A;
    if (!pressed && !ap_songtrace_on()) return 0;
    const ApSongState s = state_of(c, mgr, selected_song(c));
    ap_songtrace_selected(s.id, s.learned);
    if (!pressed) return 0;
    const char *why = ap_song_refusal(&s);
    if (why) {
        ap_songtrace("A left to the game on %u %s: %s", s.id, ap_songtrace_name(s.id), why);
        return 0;
    }
    atomic_store(&manager, mgr);
    atomic_store(&chosen, s.id);
    ap_songtrace("A taken on %u %s (ocarina kind %u)", s.id, ap_songtrace_name(s.id), s.kind);
    return 1;
}

/* f_8077d3c0 (x0 the flow's node): 1 when it ran here with no button held */
int hos_ap_song_held(Ctx *c) {
    uint32_t mode;
    if (atomic_load(&chosen) == AP_SONG_NONE) return 0;
    if (!ap_peek(atomic_load(&manager) + MODE, &mode, 4) || mode != MODE_SHEET) return 0;
    const A64Fn held = a64_lookup(HELD_BUTTONS);
    const uint64_t node = c->x[0], sp = c->x[31], mask = recomp_load64(c, node + NODE_MASK);
    if (!held || mask == sp) return 0;   /* (our own call, below) */
    const uint64_t none = (sp - 0x20) & ~0xfULL;
    recomp_store64_sp(c, none, 0);
    recomp_store64(c, node + NODE_MASK, none);
    c->x[31] = none;
    held(c);
    c->x[31] = sp;
    recomp_store64(c, node + NODE_MASK, mask);
    return 1;
}

/* f_832b4df0 (x0 the manager, x3 to x7 and [sp] its six answers, a byte each): 1 when the chosen song took the frame's place */
int hos_ap_song_notes(Ctx *c) {
    const uint32_t id = atomic_load(&chosen);
    const uint64_t mgr = c->x[0];
    if (id == AP_SONG_NONE || c->x[30] != FROM_INPUT || recomp_load32(c, mgr + MODE) != MODE_PLAY) return 0;
    const ApSongState s = state_of(c, mgr, id);
    const char *why = ap_song_refusal(&s);
    const A64Fn judge = a64_lookup(JUDGE);
    if (why || !judge) {
        drop(why ? why : "the game's judge is not there");
        return 0;
    }
    if (recomp_load8(c, mgr + NO_NOTES) & 1) return 0;   /* (the game takes no notes yet: the next frame) */
    for (int i = 3; i <= 7; i++) recomp_store8(c, c->x[i], 0);
    recomp_store8(c, recomp_load64(c, c->x[31]), 0);
    atomic_store(&chosen, AP_SONG_NONE);
    atomic_store(&handing, id);
    judge(c);
    const int asked = atomic_exchange(&handing, AP_SONG_NONE) == AP_SONG_NONE;
    atomic_store(&noteless, asked && recomp_load32(c, mgr + RESULT) == 1);
    ap_songtrace("melody %u %s handed to the judge%s: result %u, played %u", id, ap_songtrace_name(id),
                 asked ? "" : ", which did not ask for it", recomp_load32(c, mgr + RESULT), recomp_load32(c, mgr + PLAYED));
    return 1;
}

/* f_832b7400, f_832b7600 (x1 where the id goes; w0 1, recognised): 1 when the answer is the handed song */
int hos_ap_song_known(Ctx *c) {
    if (atomic_load_explicit(&handing, memory_order_relaxed) == AP_SONG_NONE) return 0;
    recomp_store32(c, c->x[1], atomic_exchange(&handing, AP_SONG_NONE));
    c->x[0] = 1;
    return 1;
}

/* f_833d2b30 (w0 1, the staff's flash of a right song's notes is over), asked by the frame after a right song alone
   (f_832b2690): 1 when that song had no notes to flash */
int hos_ap_song_flashed(Ctx *c) {
    if (!atomic_load(&noteless)) return 0;
    c->x[0] = 1;
    return 1;
}

/* f_832b4390 (x0 the manager, w1 the display mode it goes to) */
void hos_ap_song_display(Ctx *c) {
    const uint32_t was = recomp_load32(c, c->x[0] + MODE), now = (uint32_t)c->x[1];
    ap_songtrace_display(was, now, recomp_load32(c, c->x[0] + KIND));
    if (now != MODE_PLAY && now != was) drop("the ocarina went on to another display");
}

/* f_832b3610 (a wait for notes begins anew), f_832b3b10 (the ocarina is put away) */
void hos_ap_song_reset(Ctx *c) {
    (void)c;
    atomic_store(&noteless, 0);
    drop("the ocarina started over or stopped");
}

/* The sheet's A prompt, our own text. The game's message object (what f_80a8afe0 leaves in the sheet's frame, handed to the
   text setter f_80a87d10 as its x1) is a UTF-8 text's address, its byte count and an attribute word; the messages of
   LayoutMsg/Ocarina_00 are UTF-8 (MsgStdBn, encoding byte 0). The text is kept in guest memory of our own, never freed, so the
   game's message data (PlayExample, used elsewhere) is not touched. */
#define PROMPT_TEXT "Play this song"
enum { OBJ_TEXT = 0x0, OBJ_BYTES = 0x8 };

static uint64_t prompt_text(void) {
    static _Atomic uint64_t at;
    uint64_t a = atomic_load(&at);
    if (a) return a;
    a = hos_region_alloc(0x1000, 0x1000);
    if (!a) return 0;
    memcpy(GP(a), PROMPT_TEXT, sizeof PROMPT_TEXT);   /* (with its end) */
    uint64_t none = 0;
    if (atomic_compare_exchange_strong(&at, &none, a)) return a;
    return none;   /* (another thread was first; ours stays unused) */
}

/* f_834133e0, before it sets the second message on the prompt (x1 the message object, the sheet's A prompt) */
void hos_ap_song_prompt(Ctx *c) {
    const uint64_t text = prompt_text();
    if (!text) return;
    recomp_store64(c, c->x[1] + OBJ_TEXT, text);
    recomp_store32(c, c->x[1] + OBJ_BYTES, sizeof PROMPT_TEXT - 1);
}
