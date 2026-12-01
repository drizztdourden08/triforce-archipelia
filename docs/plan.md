# Kaeporalia plan

Goal: play the Switch 2 Ocarina of Time remake on PC as an Archipelago multiworld game, with
the randomizer built into the port, joinable from Archipelia like SoH. Written 2026-11-30 from
first research. Everything here is a starting point: phase 0 checks it, and the board takes over.

## What exists today (from web research, not yet verified by hand)

| Piece | Candidate | Notes |
|---|---|---|
| Randomizer to fork | Kaepora (`Kaepora-HQ/kaepora`) | C++20/Qt6/CMake, MIT, logic adapted from SoH, writes a mod for the Lichii emulator, has a tracker, no Archipelago. |
| Alternative / reference | OotrR (`Mozencaz/OotrR`) | Python, MIT, already builds `oot_remake.apworld` and has a memory and save-file client. Early, partly untested in play. |
| PC port | Hookshot (`NotRexed/Hookshot`) | Built locally from the user's own dump. Needs mesh shaders. RomFS mods use the emulator folder layout. |
| PC port | NX2navi (`tangerineturtle1/NX2navi`) | Windows only, early but playable. |
| Our own prior art | `X:/archipelia-soh` | Archipelia tab, lobby client, ported AP client, rebase routine. |

## Phase 0: confirm the ground (research only, no code)

1. Read Kaepora's source: its layout, how it builds and how it writes the mod. Also check
   whether its item and location model can map to Archipelago ids.
2. Compare Hookshot and NX2navi. For each, check:
   - license and build recipe
   - whether it has a code-mod or hook API, or only RomFS mods
   - whether we can read and write game memory or call game functions (item give, save flags)
   - activity, and Windows support

   Pick one port, and record the decision.
3. Read OotrR's apworld and client: its item and location tables, the memory addresses, the
   item delivery path, and its license. Decide: write our own apworld modelled on `oot_soh`,
   or build on OotrR's `oot_remake`. Two apworlds for one game would split players, so lean
   toward contributing upstream if theirs is sound.
4. List which SoH-fork pieces carry over: the Archipelia tab, the lobby client and the AP
   client.
5. Ask the owner (one `coord ask` each):
   - the GitHub repo names for the forks
   - which port to use, if the evidence is close

Output: `docs/phase0-findings.md` and the decisions on the board.

## Phase 1: fork and build

- Fork Kaepora into this repo as a clean fork with upstream as a remote. Our additions go in
  their own folders. Write `docs/REBASE.md`.
- Get the port building from the owner's own dump (the owner runs the dump step, and we never
  fetch game data).
- Add a build script that produces the randomizer and the port together, with a hidden smoke
  test: generate a seed, apply it, boot headless or hidden, and log that the seed loaded.

## Phase 2: randomizer inside the port

- Make the port load a Kaepora seed natively: options UI in the port's menus, seed generation
  in-process, and no separate emulator step. Keep Kaepora's standalone app working.
- Make Lichii output optional, so upstream behaviour stays intact.

## Phase 3: Archipelago

- apworld for the remake (from phase 0's decision), with item and location ids shared with
  Kaepora's tables from one source.
- An in-game client in the port that connects, sends checks when locations are collected,
  receives and gives items, handles deathlink and goal completion, and resyncs on reconnect.
  Port the SoH AP client's structure.
- Test against a local Archipelago server with two slots (two hidden instances, or one remake
  slot plus a SoH or generic text client).

## Phase 4: Archipelia

- In-game Archipelia tab: join a lobby, or connect to a plain AP server, with the randomizer
  options built in, the same as SoH.
- On the Archipelia side, add the game entry, options and YAML through `client-kit`. That is
  the Archipelia lead's work: send it the request (`coord lead archipelia`).
- Test the lobby client against `createFakeServer`, then end to end with the Archipelia app.

## Phase 5: release

- Release builds ship code and patches only, never game data. Write a README covering: dump
  your game, build the port, run Kaeporalia.
- The owner tests a visible build. Publish only when the owner approves.

## Open questions for the owner

- Which port, Hookshot or NX2navi? Phase 0 recommends one.
- Fork Kaepora (the plan's default) or build on OotrR?
- The GitHub repo name and visibility.
- The Kaepora/Kaeporalia name closeness: credit upstream clearly in the README.
