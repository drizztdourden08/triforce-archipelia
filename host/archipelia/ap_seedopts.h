/* Archipelia: a setting of the seed whose mod is on, read from the settings file beside its game files:
   <mods>/<seed folder>/ootrr/settings.json, a flat {"<setting id>": value} object. The launcher's local seeds
   (`~Randomizer <seed>`, launcher/Logic/Randomizer/Randomizer.cs) carry it with only the values that differ from the
   defaults; an Archipelago seed (`~Archipelia <seed_key>`) carries every value, written by the client from its patch
   (gpu/vk/archipelia/ap_seed_settings.h). The game reads only romfs and exefs under a mod, so the file lies there unread. */
#pragma once
#include <stddef.h>
#include "ap_modswitch.h"   /* ApFs */

#define AP_SEED_SETTINGS_FILE "ootrr/settings.json"

/* The string value of setting `id` in the seed mod that is on (a `~Archipelia ` or `~Randomizer ` folder, not off):
   1 and `out` filled; 0 the file has no such string value (the setting is at its default); -1 no seed mod is on;
   -2 a seed mod is on but its settings file cannot be read. */
int ap_seedopts_value(const ApFs *fs, const char *mods_dir, const char *id, char *out, size_t cap);
/* A setting that is on or off, in the same file: 1 it is true, 0 it is not (or at its default); -1 and -2 as above */
int ap_seedopts_on(const ApFs *fs, const char *mods_dir, const char *id);
/* The same over the file's text alone (no file system): 1 found, 0 not. */
int ap_seedopts_parse(const char *text, const char *id, char *out, size_t cap);
int ap_seedopts_parse_on(const char *text, const char *id);   /* 1 the value is true */
