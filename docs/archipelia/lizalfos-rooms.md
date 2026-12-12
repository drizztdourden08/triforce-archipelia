# Dodongo's Cavern: the two Lizalfos rooms

## The fault (the game's own)

Each of the cavern's two mini-boss rooms (the lower, room 5, and the upper, room 16) has a front door that plays a scene
and a back door that plays none. The room's pair of Lizalfos is placed with `Dynamic.IsIntendedForEventAppear` true, so
each stays hidden until the front door's scene shows it. A Link who comes in by the back door, or who drops from the upper
room into the lower one, meets no enemy, and both doors stay locked until the pair is dead: a softlock.

The room's module also creates its pair when its saved value is true: `DodongoCavern_AppearLizalfos_1F` (lower room, hash
`0xab6fe0d2`) and `DodongoCavern_AppearLizalfos_2F` (upper room, hash `0xaf24307b`). Alone, that makes invisible enemies.

## What we do (two parts, as Kaepora does)

Credit: the idea and the four placement ids are from Kaepora (`Kaepora-HQ/kaepora`, MIT: `patcher/mod.cpp` `StandLizalfos`,
`generator/remake.cpp`, `remake/README.md`).

1. **The map** (`ap_lizalfos_map.c`, `ap_lizalfos_patch.c`). At the start, once the mods are indexed and when a seed's mod is
   on, the host reads `Banc/DodongoCavern/DodongoCavern_Static.bcett.byml.zs` where the game reads it (the seed's mod, which
   keeps its other chest contents, else the player's RomFS), unpacks it with the map files' dictionary, and sets the four
   Lizalfos' bool (hashes `11294355317777031047`, `142426840690835842`, `1539353330400110799`, `2541558834648863509`) from
   true to false. A BYML bool lives in the dictionary entry's own word, so the file keeps its size. The change is refused
   (logged, nothing done) when an actor is missing, is not a bool, the four are not all true, or the Dynamic dictionary is
   shared with an actor that is not one of the four (`ap_byml_refs.c` counts the references). The result is packed as a zstd
   frame of raw blocks (`ap_zstd_raw.c`: no encoder, no dictionary id), read back with the host's own decoder and compared, and
   kept in `<game>/archipelia/maps/DodongoCavern_Static.<seed>.bcett.byml.zs`. Nothing is written into a seed's mod folder or
   the RomFS, so a seed stays as built. The game's open of that one file is pointed at the copy (`ap_filecopy.c`,
   `hos_archipelia_file_redirect`, one call in `nn_fs.c`), and the memory figure for it is raised to hold the copy (`mods.c`, one call).
2. **The saved values** (`ap_lizalfos_flags.c`, called from `ap_link.c`). With a seed on, part 1 done and a save in play, each
   of the two values that is false is set. Without part 1 they are left alone. A cleared room removes its pair by itself.
   Nothing happens in a game without a seed.

The game's reader needs nothing beyond a valid zstd frame with the content size in its header: raw blocks never use the
dictionary, a frame with no dictionary id is read by the decoder that has one, and the unpacked size is unchanged.

Log line at the start: `archipelia: Dodongo's Cavern's Lizalfos rooms ...` (stand: the game opens the copy, already stand, or
left as they are with the reason).

Test of the pure parts: `tests/archipelia/lizalfos_test.c` (run by `tests/test_archipelia_host.py`).
