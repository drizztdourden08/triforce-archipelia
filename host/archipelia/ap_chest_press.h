/* Archipelia chest tool: its button presses, held for a number of the game's frames (presents), as the control bridge's
   "press" with "frames" holds them (host/control.c hos_control_input). A press timed in wall-clock milliseconds
   (host/nn_hid.c hos_hid_tap) falls between two of the game's input reads when a frame takes longer than the hold (a hidden
   run plays at 2 to 8 frames a second), so the game never sees it */
#pragma once
#include <stdint.h>

#define AP_CHEST_PAD_A 1ULL   /* (host/nn_hid.c B_A, bit 0) */

/* buttons held from the game's next input read for frames presents; replaces a press under way. Any thread */
void ap_chest_press(uint64_t buttons, int frames);
void ap_chest_press_cancel(void);
int ap_chest_press_busy(void);    /* 1 while the press is asked or held */
int ap_chest_press_reads(void);   /* the game's input reads that carried the last press */

/* host/nn_hid.c, each input read of the game, after the player's devices and the scripts are in buttons */
void hos_archipelia_chest_pad(uint64_t *buttons);
