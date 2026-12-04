/* Archipelia: A on a refused entry of the game's Load list (ap_loadlist.h) never reaches the game. host/nn_hid.c calls
   hos_archipelia_pad with each read's buttons, after the keys, the pads and the scripted presses are in them
   (host_taps_now, HOS_INPUT_SCRIPT): a press of A that starts while the cursor is on a refused entry is taken out of every
   read until A is let go, so the game neither starts loading that save nor sees the press later on another entry. The
   press sounds as the system menu's cancel (HOS_MENU_SOUND_MODS_BACK, the Load list's own menu family; the game has no
   refusal sound of its own here), at the Menu sounds row's volume. */
#include <stdint.h>
#include "../../gpu/vk/vk_api.h"   /* HOS_MENU_SOUND_MODS_BACK */
#include "../hos.h"
#include "../menu_sound.h"
#include "ap_loadlist.h"

#define PAD_A 1ULL   /* (host/nn_hid.c B_A, bit 0) */

void hos_archipelia_pad(uint64_t *buttons) {
    static int held, taken;   /* (the game's input reads: one thread) */
    const int a = (*buttons & PAD_A) != 0;
    int slot = -1;
    if (a && !held && ap_loadlist_refused_focus(&slot)) {
        taken = 1;
        const int64_t now = hos_now_ns();
        hos_menu_sound_play(HOS_MENU_SOUND_MODS_BACK, now);
        hos_log("archipelia: A on the Load list's entry of slot_%02d refused: its save is not this seed's", slot);
    }
    if (!a) taken = 0;
    held = a;
    if (taken) *buttons &= ~PAD_A;
}
