/* Archipelia: the host's entry points (host/hos_main.c calls them) */
#pragma once
#include <stdint.h>
#include "../hos.h"
void hos_archipelia_tick(Ctx *c, int64_t now_ns); /* game thread, every frame: the menu screens' update (title, file select) and Link's update */
void hos_archipelia_start(const char *image_path); /* before hos_mods_init: ap_modswitch */
