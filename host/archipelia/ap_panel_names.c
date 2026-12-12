/* Archipelia: the panel header's names from the game's memory (see ap_panel_names.h). Read only.
   The path, checked in a running game by its memory: the frame screen +0x30 is the head of the layout's list of parts, a node of
   two links at part +0x48 (the list ends at the head + 8); each part named Pa_Category_00..02 (a pointer at part +0x78) owns its
   screen at +0x30 and holds, inline, its text panes: the pane named T_Text_00 has the name's pointer in its string slot, 0x38
   before the pane's name slot, 0x18 before it again... (name slot - 0x18 = the pointer to the shown text). The slot's place in
   the part is found by the pane's name each time it is not where it was, never taken as fixed (the first part's is 8 earlier) */
#include "ap_panel_names.h"
#include <stdio.h>
#include <string.h>
#include "../../gpu/vk/vk_api.h"   /* HOS_OPT_AP_PANEL */
#include "ap_guest.h"

#define FRAME_VTABLE 0x84c08aa0ULL
#define PARTS 3
#define NODE_AT 0x48         /* the part's link in its list: previous, next */
#define NAME_AT 0x78         /* the part's name's pointer, its length at +0x80 */
#define OWNER_AT 0x30        /* the part's screen */
#define PART_SPAN 0x53a0     /* the parts' distance: all a part's panes lie within it */
#define SLOT_TO_TEXT 0x18    /* the pane's name slot back to its shown text's pointer */
#define TEXT_MAX 47          /* a name's bytes, as the renderer takes (trk_panel_names.cpp) */
#define EVERY_NS 400000000LL
#define LIST_MAX 64
#define NAME_CHUNK_FLAG 0x40000000   /* HOS_OPT_AP_PANEL's value: a chunk of a name, tab << 28, chunk << 24, three bytes */

void rx_option_set(int id, int value);

static struct {
    int64_t next_ns;
    uint64_t slot[PARTS];        /* a part's text pane's name slot, 0: not found yet */
    uint64_t part[PARTS];
    char sent[PARTS][TEXT_MAX + 1];
    int sent_known[PARTS], logged;
} st;

/* the NUL-ended string at a: printable UTF-8, 1..cap-1 bytes; 0 when it is not */
static int read_text(uint64_t a, char *out, size_t cap) {
    if (!ap_peek(a, out, cap)) {   /* (a string near the end of the space: shorter reads) */
        size_t n = 0;
        for (; n + 1 < cap && ap_peek(a + n, out + n, 1) && out[n]; n++) {}
        out[n] = 0;
        return n > 0 && n + 1 < cap;
    }
    size_t n = strnlen(out, cap);
    if (n == 0 || n >= cap) return 0;
    for (size_t i = 0; i < n; i++) {
        const unsigned char ch = (unsigned char)out[i];
        if (ch < 32 || ch == 127) return 0;
        if (ch >= 0xf8 || (ch >= 0x80 && ch < 0xc0 && (i == 0 || (unsigned char)out[i - 1] < 0x80))) return 0;   /* (a stray byte) */
    }
    return 1;
}

static int name_is(uint64_t pointer_at, const char *want) {
    char buf[32];
    return read_text(ap_peek64(pointer_at), buf, sizeof buf) && !strcmp(buf, want);
}

/* the part named Pa_Category_0<tab> of this frame screen, 0 when none */
static uint64_t find_part(uint64_t screen, int tab) {
    const uint64_t head = ap_peek64(screen + OWNER_AT) + 8;
    char want[16];
    snprintf(want, sizeof want, "Pa_Category_%02d", tab);
    uint64_t node = ap_peek64(head + 8);
    for (int i = 0; i < LIST_MAX && node && node != head; i++, node = ap_peek64(node + 8)) {
        const uint64_t part = node - NODE_AT;
        if (ap_peek64(part + OWNER_AT) == screen && name_is(part + NAME_AT, want)) return part;
    }
    return 0;
}

/* the part's pane T_Text_00: its name slot, found by the name; still where it was or searched in the part's span */
static uint64_t find_slot(uint64_t part, uint64_t was) {
    if (was && was > part && was < part + PART_SPAN && name_is(was, "T_Text_00")) return was;
    uint8_t span[PART_SPAN];
    if (!ap_peek(part, span, sizeof span)) return 0;
    for (uint64_t o = 0; o + 8 <= PART_SPAN; o += 8) {
        uint64_t v;
        memcpy(&v, span + o, 8);
        if (v >= 0x100000 && v < HOS_GUEST_SPACE && o > 0x40 && name_is(part + o, "T_Text_00")) return part + o;
    }
    return 0;
}

static void send(int tab, const char *text) {
    const size_t n = strlen(text);
    for (size_t c = 0; c * 3 <= n; c++) {   /* (the chunk holding the NUL ends the name) */
        int bytes = 0;
        for (int i = 0; i < 3; i++) {
            const size_t at = c * 3 + (size_t)i;
            bytes |= (at < n ? (unsigned char)text[at] : 0) << (8 * i);
        }
        rx_option_set(HOS_OPT_AP_PANEL, NAME_CHUNK_FLAG | tab << 28 | (int)c << 24 | bytes);
    }
}

void ap_panel_names_tick(uint64_t screen) {
    const int64_t now = hos_now_ns();
    if (now < st.next_ns || ap_peek64(screen) != FRAME_VTABLE) return;
    st.next_ns = now + EVERY_NS;
    int changed = 0;
    for (int tab = 0; tab < PARTS; tab++) {
        char text[TEXT_MAX + 2] = "";
        const uint64_t part = find_part(screen, tab);
        if (part) {
            st.slot[tab] = part == st.part[tab] ? find_slot(part, st.slot[tab]) : find_slot(part, 0);
            st.part[tab] = part;
            if (!st.slot[tab] || !read_text(ap_peek64(st.slot[tab] - SLOT_TO_TEXT), text, sizeof text) || strlen(text) > TEXT_MAX) text[0] = 0;
        } else {
            st.part[tab] = 0, st.slot[tab] = 0;
        }
        if (st.sent_known[tab] && !strcmp(text, st.sent[tab])) continue;
        if (!st.sent_known[tab] && !text[0]) continue;   /* (none yet, none still: the renderer has the English ones) */
        send(tab, text);
        snprintf(st.sent[tab], sizeof st.sent[tab], "%s", text), st.sent_known[tab] = 1, changed = 1;
    }
    if (changed && !st.logged)
        st.logged = 1, hos_log("archipelia: the panel's names: %s, %s, %s", st.sent[0], st.sent[1], st.sent[2]);
}
