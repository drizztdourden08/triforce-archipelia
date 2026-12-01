/* Archipelia: the host's real folders and file system for ap_modswitch and the room file (the only OS code of host/archipelia) */
#pragma once
#include <stddef.h>
#include "ap_modswitch.h"

void ap_osfs_real(ApFs *fs);                                   /* the real file system, logging through hos_log */
int ap_osfs_game_dir(char *out, size_t cap);                   /* the game folder (the exe's, as host/mods.c has it), 1 found */
int ap_osfs_mods_dir(char *out, size_t cap);                   /* HOS_MODS, or <game>/mods, as host/mods.c indexes it */
/* ApRoomPathFn: <save folder>/archipelia-<seed_key>.txt, else <game>/archipelia/rooms/<seed_key>.txt (folders made) */
int ap_osfs_room_path(void *user, const char *seed_key, char *out, size_t cap);
