# Update pack

`tools/archipelia/update_pack.py` makes a small folder that updates a player's existing Triforce game folder (about
200k files, 60 GB) by shipping only the files that changed. Nothing runs Python on the player's side: only `.cmd` and
PowerShell 5.1 scripts, which work on paths with spaces and on UNC paths.

    X:/triforce-tools/v0.9.0/tools/python/python.exe -I tools/archipelia/update_pack.py --new <built folder> --old <player's folder> --out <pack folder>

`--old` is only read. `--out` must be absent or empty. Files are compared by size, then SHA-256. The rules are the
explicit lists in `update_pack_rules.py` (include: what `nx2/make_game.py` and `nx2/build.py` write; exclude: saves,
mods, logs, settings, caches, the player's dump, per-seed data in `archipelia/`). Exclude outranks include. A file in
neither list is printed as `unclassified` and not shipped.

The pack: `files/` (changed and added files), `manifest.txt` (changed, added, gone: gone is listed, never deleted),
`Apply update.cmd`/`.ps1`, `Go back to previous version.cmd`, `go-back.ps1`, `update-common.ps1`.

**Apply** (`Apply update.cmd <game folder>`, or drop the folder on it, or it asks; `-DryRun` lists counts and size): refuses
without `Triforce.exe` or while it (or `triforce_vk.dll`) is in use (opened for exclusive write, so a share is covered),
checks free space, copies each file to be replaced to `_previous\<stamp>\files\`, writes `record.txt`, verifies the
backup, puts the go-back pair in place, then copies the new files. If the copy stops, it says to run go-back.

**Go back** (`Go back to previous version.cmd` at the game root, script in `_previous\`): same in-use refusal; for the
newest stamp not yet undone it restores the replaced files, deletes only the files the record lists as added, writes
`undone.txt`. Record paths that are absolute or contain `..` stop it before anything changes.
