# The flag tool

A hidden test sets a game bool by name, so it can reach the Archipelago goal without playing to the end. The goal path
itself is untouched: `ap_watch.c` reads the game bool `OOTRR.Goal.<seed key>`, sends `W`, the bridge turns it into
`StatusUpdate GOAL`, and `ap_watch_goal_acked` runs on the server's answer. In a real run the randomizer's mod sets that
bool at the real goal; the tool sets it by hand.

Code: `host/archipelia/ap_flag_parse.c` (the arguments, and the goal's name), `ap_flag_tool.c` (the ask left by the
controller's thread, set on the game's thread). The hooks outside our folder: `host/nn_hid.c` passes `!flag` lines on
(`live_input`, beside `!chest`); `ap_link.c` calls `ap_flag_tick` at the top of `hos_archipelia_tick`.

## Use it from a hidden test

Start the game with `HOS_INPUT_LIVE=<file>`, load a save (and join the room), and add a line to the file:

    !flag goal
    !flag OOTRR.AP.Busy 0

`!flag <bool name> <0|1>` sets that game bool through the game's own setter (`ApGameData.set_bool`), on the game's thread,
once a save is loaded and no map is loading (until then the ask waits). `!flag goal` is `!flag OOTRR.Goal.<seed key> 1`,
the key being the run's (`ap_link_run_seed`: the joined room's, else the seed whose mod is on); `!flag goal 0` clears it.
A new ask replaces one not yet taken.

Log lines (`hos_log`):

- `flag-tool: set <name> = <v> (was <old>)`
- `flag-tool: refused <name>: <why>` for a name the game has no bool of, or a setter that did not run
- `flag-tool: refused: <why>` for arguments that do not read (no name, no value, a value not 0 or 1, `goal` with no seed key)
- `archipelia: the watch reads the goal flag OOTRR.Goal.<seed key>`, once per seed when the session starts

The test is `tests/archipelia/flag_parse_test.c` (the arguments and the goal's name, no game), run by
`tests/test_archipelia_host.py`.
