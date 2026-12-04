/* Archipelia: the slot gate of this run and the save files the game opens (see ap_slothook.h) */
#include "ap_slothook.h"
#include <string.h>
#include "../hos.h"
#include "../save_files.h"   /* save_card_slot_of */

static ApSlotGate slots;   /* (zero until ap_link.c's start: off, every call passes) */

ApSlotGate *ap_slots(void) { return &slots; }

void hos_archipelia_save_opened(const char *guest_path, int write) {
    if (!slots.on || !guest_path || strncmp(guest_path, "save:", 5)) return;   /* (the save's mount: "save:/slot_03/progress.sav") */
    const int slot = save_card_slot_of(guest_path);
    if (slot < 0) return;
    if (write) {
        ap_slotgate_wrote(&slots, slot);
        return;
    }
    const size_t n = strlen(guest_path);
    if (n < 13 || strcmp(guest_path + n - 13, "/progress.sav")) return;   /* (its caption is the list's: read at the start) */
    ap_slotgate_opened(&slots, slot);
    hos_log("archipelia: the game loads the save in slot_%02d", slot);
}
