/* Archipelia: the host's real folders and file system for ap_modswitch and the room file (the only OS code of host/archipelia) */
#pragma once
#include <stddef.h>
#include "ap_bindgate.h"
#include "ap_modswitch.h"
#include "ap_slotbind.h"   /* AP_SLOTS_FILE */

void ap_osfs_real(ApFs *fs);                                   /* the real file system, logging through hos_log */
int ap_osfs_game_dir(char *out, size_t cap);                   /* the game folder (the exe's, as host/mods.c has it), 1 found */
int ap_osfs_mods_dir(char *out, size_t cap);                   /* HOS_MODS, or <game>/mods, as host/mods.c indexes it */
/* ApRoomPathFn: <save folder>/archipelia-<seed_key>.txt, else <game>/archipelia/rooms/<seed_key>.txt (folders made) */
int ap_osfs_room_path(void *user, const char *seed_key, char *out, size_t cap);
/* the binding file of the save file this run plays (<its folder>/AP_BIND_FILE, ap_bind.h): 1 when that folder is known */
int ap_osfs_bind_io(ApBindIo *io);
/* the slots file of that save file (<its folder>/AP_SLOTS_FILE, ap_slotbind.h: each save's seed): 1 when the folder is known */
int ap_osfs_slots_io(ApBindIo *io);
int ap_osfs_had_save(void);   /* 1 when that folder held a save at the start */
/* the folder of that save file's slots, "<its folder>/save/<uid>" (slot_00 to slot_11 in it), and its separator: 1 found */
int ap_osfs_slots_dir(char *out, size_t cap, char *sep);
/* <game>/archipelia/maps/<name> (folders made): the changed copies of game files of ap_filecopy.h: 1 found */
int ap_osfs_maps_path(const char *name, char *out, size_t cap);
