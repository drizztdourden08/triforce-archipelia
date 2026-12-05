# The chest tool

A hidden test names a chest by its randomizer location name. The game puts Link in front of that chest, facing it, and
presses A. The game's own chest opening then runs, so the randomizer's check is found by the location watch and goes up
to the Archipelago server like a player's (`ap_watch.c`, the `C` line). Nothing fakes the check.

Code: `host/archipelia/ap_chest_tool.c` (the age, the teleport and the settling), `ap_chest_try.c` (the stand points, A
and the verdict), `ap_chest_run.h` (the state they share), `ap_chest_ask.c` (the command, and the chest it names found),
`ap_chest_table.c` (the chests), `ap_chest_romfs.c` and `ap_chest_byml.c` (where a chest stands and the chests near it,
read from the map files the game reads: the randomizer mod's where it has them, else the player's own RomFS),
`ap_chest_stand.c` (the stand points, and where Link is against the chest), `ap_chest_press.c` (A held for a number of
the game's frames). The hooks outside our folder: `host/nn_hid.c` passes `!chest` lines on and adds the tool's
press to each input read (`hos_archipelia_chest_pad`), and `host/hos_main.c` calls the tick at Link's update and has
`hos_oot_place_link` (Link moved by his character controller and turned through the flight's two hooks).

## Use it from a hidden test

Start the game with `HOS_INPUT_LIVE=<file>`, load a save, and add a line to the file once Link is in play:

    !chest KF Midos Top Left Chest

- `!chest <name>`: the location name, in any case, or the chest's placement id (decimal).
- `!chest <name> @adult` or `@child`: open it as that age instead of the table's age.
- `!chest list`: logs every chest in the table.

A new `!chest` replaces one still under way. Wait for the result line before you send the next. The steps are: switch
age if needed (the Debug tab's age switch), teleport to the chest's map (the Debug tab's teleport), wait for 1.5 s and 20
frames of play with no event and no load (a map's entry event can start a few frames in), then hold Link at the chest,
facing it, until the game's A prompt reads exactly `Open` (the GameData String64 the control bridge's status shows as
`prompt`). Then A is held for 6 of the game's frames, as the bridge's `press` with `frames` holds it, and Link is held at
the spot until the game reads it. No `Open` within 2 s and 12 frames, or no opening within 2 s after A, and the tool
tries the next stand point. While the opening's event plays, it presses A every 1.5 s to close the item message.

An event the tool did not start (the Fairy Ocarina message on load, an Archipelago "Received ..." item message, a map's
entry event) needs A to close. In the age, teleport and settle steps (`ap_chest_clear.c`, `ap_chest_tool.c`) the tool
advances it with its own frame-held A press (6 frames), at most one per 1.5 s, and gives up after 10 presses or 30 s of
that event: `failed ...: an event it did not start kept playing: n A presses in t s (A prompt "...", map ...)`. It presses
only while an event really plays: the frame the event ends, a press still held is let go (a press held on in a slow
game would fall on whatever the game offers next), and it never presses while the A prompt reads `Open`. It never
presses while the chest's own event plays in these steps (after its A, the closing step does, with the same two
rules). If a chest other than the target opens (its own flag goes 0 -> 1 while the target's stays 0, checked as soon
as A was sent and all through the closing event) the ask fails at once and names it: `failed <name>: A opened the
chest <kind> <id> near it instead of this one (its flag false -> true; this one's 0 -> 0)`; no other stand point is
tried, since an opened chest is not undone (I-84, e2e21: the Mido bottom right chest opened for the bottom left). Each of those three steps also ends at 120 s with
`waited 120 s with the game ..., ... and the map ... (the chest's is ...)`. The game data gives no event or message name,
so the line names the A prompt and the map.

The stand points (`ap_chest_stand.c`): 8 bearings from the chest's front (0, +45, -45, +90, -90, +135, -135, 180
degrees; +90 is the chest's local -X), and at each the reach (the row's, else 0.75 m from the chest's centre), 0.15 m
nearer and 0.15 m farther: 24 in all, the front first. A stand point less than 0.25 m nearer this chest than another
chest on the same floor (within 1.5 m of its height; the chests within 3 m on the ground, read from both map files) is
left out, since the game could offer that chest's `Open` there.

The verdict is the chest's own flag, `IsTreasureBoxOpen.<id>`: **opened** only once it is set and the opening's event
has been over for 1 s (or it is set when an event still plays 25 s on). An event after A that leaves it false for 4 s is
checked against the flags of the chests near it: the line says whether A opened one of them or changed no chest's flag,
and the next stand point is tried. When no stand point is left, the `failed` line gives a clear reason from what the
spots showed (below).

Why frames and the prompt (e2e20, the first run): the game played at 2 to 8 frames a second hidden, so a press of 150 ms
by the wall clock (`hos_hid_tap`) often fell between two input reads and was lost, and a press made before the game
offered `Open` did nothing. The tester's A through the control bridge, sent once the prompt read `Open`, opened them.

Why these stand points (e2e21): 1 m from the centre the game offered `Open` for none of the Mido, Deku Map or Goron City
chests, and it offered the Mido Top Right chest's 0.83 m from it. The Mido Top Left chest's old -X stand was 0.81 m from
Top Right and 1.01 m from Top Left, so A there opened Top Right and Top Left's flag rightly stayed false. The Deku Map
chest's `Open` came at 0.93 to 0.96 m, on the edge of its zone, and Link, let go for A, slid out of it before the game
read A. The Goron City Maze Left chest is closed in by rocks: the prompt read `Empty` on three sides and the rock's
`Have` on the fourth, which pushed Link off.

## Log lines (triforce_log.txt)

| Line | Meaning |
|---|---|
| `chest-tool: asked for <name>` | the command was taken |
| `chest-tool: <name>: <kind> at x y z, rotate rx ry rz, front fx fz, dungeon room r (<map file>, a mod's), as the child on <map>; n other chests within 3 m; its flag IsTreasureBoxOpen.<id> is in the game data` | the chest was found (`dungeon room r` or `no dungeon room`; `a mod's` or `the RomFS's`: the file the game reads); `is NOT in the game data` means the flag has another name |
| `chest-tool:   near it: <kind> <id> at x y z` | one line per chest near it |
| `chest-tool: switching Link to the adult (ask n)` / `teleport to <map> (destination d) (ask n)` | a step was asked for (at most 3 times) |
| `chest-tool: spot k/24 (+45 deg, 0.75 m) left out: nearer the chest <kind> <id> at x y z` | that stand point is not tried |
| `chest-tool: spot k/24: put at x y z yaw r, +45 deg from the front of <name>, 0.75 m from it` | Link is held there |
| `chest-tool: the game offers Open: A held 6 frames, Link held (its flag 0) [...]` | the prompt read `Open`; A was sent |
| `chest-tool: no Open prompt in 2 s (Link was pushed off the spot): the next spot [...]` | the game did not offer the chest there; `pushed off` when Link ended more than 0.15 m from where he was put |
| `chest-tool: no opening in 2 s after A: no chest's flag changed (this one's 0 -> 0, n input reads carried A): the next spot [...]` | A reached the game n times and nothing opened |
| `chest-tool: an event played after A but this chest's flag stayed false: A opened the chest <kind> <id> near it instead of this one (...)` (failed, no next spot) | the event was another chest's opening; `no chest's flag changed` when it was none's |
| `chest-tool: an event started while Link was held at spot k: waiting for it to end` | the hold starts again after it |
| `chest-tool: an event it did not start plays (A prompt "...", map ...): A held 6 frames to advance it (press n of 10)` | one line per press on a message or event the tool did not start |
| `chest-tool: <name>: the chest opens (an event started after A; its flag 0 -> 0)` | an event started, or the open flag was set (`its flag was set`) |
| `chest-tool: opened <name> (flag IsTreasureBoxOpen.<id> 0 -> 1) [...]` | **success**: the event is over and the flag is set |
| `chest-tool: refused <name>: <why>` | not started: not in the table, already open, the RomFS could not be read |
| `chest-tool: failed <name>: <why>` | started but did not finish: the age, the teleport, the controller, no opening |
| `chest-tool: dropped <name>: a new ask replaces it` | a later `!chest` came first |

`[...]` on a step's or a result's line, once Link was put: `[spot k/24, +45 deg, 0.75 m: put at x y z yaw r; Link at x y
z, d m from the chest, a deg from its front, +dy m above it; its room r; prompt "<the A prompt>"; f frames, s s]`. Link's
place, the frames and the time are read when the line is logged (when A is sent, or when the step gives up), so a line
shows whether Link stayed where he was put, which floor he is on against the chest, and where the game offered `Open`.

The `failed` line once every stand point is spent names the reason, then counts the spots (tried, left out, `Open`
offered, Link pushed off, the prompt `Empty` or nothing, another prompt):

- `A where the game offered Open did not open it (...)`: A was read and nothing of this chest opened.
- `closed in: something at the chest offers "<prompt>" and pushed Link off; Link cannot reach its open side now`: an
  obstacle (rocks, for the Goron City Maze Left chest) stands where Link would; it needs an item first.
- `the game offered "<prompt>" there, never Open`, `Link was pushed off and the game offered no action: the chest is
  walled off`, `the game offered no action at any of them: the chest is not in this map or room`, `every stand point is
  nearer another chest than this one`.

`IsTreasureBoxOpen.<id> is not in the game data` after an event means the flag has another name.

A test reads `opened <name>`, then checks that the server has the location (the client's `A` line, or the room).

## The chests

| Name | Age | Map (teleport) |
|---|---|---|
| KF Midos Top Left Chest | child | Kokiri Forest (0) |
| KF Midos Top Right Chest | child | Kokiri Forest (0) |
| KF Midos Bottom Left Chest | child | Kokiri Forest (0) |
| KF Midos Bottom Right Chest | child | Kokiri Forest (0) |
| KF Kokiri Sword Chest | child | Kokiri Forest (0) |
| Deku Tree Map Chest | child | Inside the Deku Tree (19) |
| GV Chest | adult | Gerudo Valley (15) |
| GC Maze Left Chest | adult | Goron City (11) |

The Mido chests can be opened as either age (`@adult`), so two players can each open different ones.

## Add a chest

1. Find the location in OOTRR's `data/locations.json` (the pinned commit, `ootrr-pin.md`). Take its `name`, `refs[0].hash`
   and `folder`. The map files in `refs[0].files` must be the map the teleport reaches, as `<map>_Dynamic` or
   `<map>_Static`.
2. Take the teleport destination whose map is that map: the index in `oot_destinations` (`host/hos_main.c`).
3. Add a row to `chests[]` in `ap_chest_table.c`: name, hash, folder, destination, age (0 child, 1 adult) and reach (0
   for the default 0.75 m from the chest's centre; raise it for a big chest).

Only identifiers go in the table. Where the chest stands, which way it faces and the chests near it are read when the
command runs, from the map files the game reads (`hos_mods_romfs`: the randomizer's patch has its own, else the player's
RomFS). Never put game files or numbers taken from them in bulk into the repo.

## Limits

- The chest's front is taken as its local +Z turned by its whole Rotate (X, then Y, then Z; radians, degrees are
  converted): a Rotate of (pi, y, pi) faces pi - y. The first run read Y alone, and the Kokiri Sword
  chest had Link beside it from both sides. If a run shows `Open` offered only near +90 or -90 degrees, the reading of
  the chest's front is still wrong: report the `rotate` line.
- A chest behind an obstacle Link cannot pass at his age (rocks needing the Hammer, a gate) is not opened: the tool
  reports it closed in rather than move Link through it.
- Chests in grottos, behind switches or that appear only after an event are not in the table: the teleport and the
  position alone do not make them openable.
