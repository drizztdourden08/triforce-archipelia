/* Archipelia: the slot gate of this run (ap_slotgate.h) and what the host tells it */
#pragma once
#include "ap_slotgate.h"

ApSlotGate *ap_slots(void);   /* this run's (ap_link.c sets it up at the start and gives it to the file gate) */
/* host/nn_fs.c, every file of the save the game opens (any of its threads): a slot's progress.sav read is that save loaded,
   a slot's file opened to be written is that slot saved in */
void hos_archipelia_save_opened(const char *guest_path, int write);
