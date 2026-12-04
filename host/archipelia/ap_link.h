/* Archipelia: the host's entry points (host/hos_main.c calls them) */
#pragma once
#include <stdint.h>
#include "../hos.h"
void hos_archipelia_tick(Ctx *c, int64_t now_ns); /* game thread, every frame: the menu screens' update (title, file select) and Link's update */
void hos_archipelia_start(const char *image_path); /* before hos_mods_init: ap_modswitch */
void hos_archipelia_menu_tick(uint64_t screen);    /* host/oot_menu.c, each menu screen's update: the Load list's marks (ap_loadlist.c) */
/* the seed key of the run this game plays: the joined room's, else the seed whose mod is on; "" none (game thread) */
const char *ap_link_run_seed(void);
