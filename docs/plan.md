# Triforce Archipelia plan (formerly Kaeporalia)

Goal: play the Switch 2 Ocarina of Time remake on PC, in the Triforce Project port, as a
randomizer and as a multiworld game: Archipelago by default, and Archipelia lobbies too, the
same as our SoH fork. The owner asked for the whole thing to be built unattended
(2026-11-30). This plan is the starting point; the board takes over.

## Decisions already made (owner, 2026-11-30)

- **Base:** a fork of the Triforce Project (`https://git.triforceproject.com/triforce/source`,
  GPL-3.0-or-later). Formerly NX2navi.
- **Randomizer:** Triforce already runs OOTRR (`ootrando/ootrr`, GPL-3.0) for single-player
  seeds; we keep it and do not build a second randomizer (owner, 2026-11-30). Kaeporalia's
  changes are only what Archipelago and Archipelia need: runtime hooks, the client, the
  apworld and its repository, and the Archipelia entry. Kaepora and Mozencaz/OotrR are
  references for tables, addresses and client behaviour.
- **Multiworld:** Archipelago and Archipelia both. Support what the SoH fork supports
  (`X:/archipelia-soh`), the way it does it.
- **Repo:** `drizztdourden08/kaeporalia` on GitHub, public. The fork carries Triforce's
  history, with `upstream` pointing at the Forgejo repo.

## Phase 0: read the ground (sub-agents, read only)

1. **Triforce source:** layout (builder, gpu, host, launcher, nx2, setup), how the build
   runs, how the OOTRR randomizer is wired in, how mods and exefs patches are applied, the
   in-game Options tabs, and where game memory and functions can be reached from host code
   (giving items, reading flags, save data).
2. **SoH integration:** read `X:/archipelia-soh`: its docs, the Archipelia tab, the lobby
   client, the AP client, options, the release entry for Archipelia, the CI and
   `docs/REBASE.md`. Output: a checklist of every feature and behaviour Kaeporalia must
   match, and how each was built there.
3. **Kaepora and OotrR:** logic, item and location tables, settings, memory addresses,
   the apworld, licenses. Decide what to reuse (with credit) and what to rewrite.
4. **The owner's dump and toolchain:** find whether a Triforce setup and dump already exist
   on this machine. Never download one. If none is found, ask the owner once where the dump
   is, and carry on with everything that does not need it.

Output: `docs/phase0-findings.md`, plus the SoH parity checklist as board items.

## Phase 1: fork and build

- Clone Triforce, add the `upstream` remote, create the public GitHub repo and push.
- Our additions go in their own folders (for example `kaeporalia/`). Write `docs/REBASE.md`.
- A hidden build and smoke test script: build from the owner's dump, boot hidden, and log
  that the game reached the title screen.

## Phase 2: multiworld hooks on top of OOTRR

- Keep Triforce's OOTRR integration for single-player. Add only what multiworld needs: a
  seed built from an AP slot (OOTRR settings plus remote-item placeholders), one item and
  location id table shared with the apworld, and the options the SoH fork exposes.
- Item give and location-check hooks in host code, tested with a debug seed.

## Phase 3: Archipelago

- The apworld for the remake: build on OotrR's `oot_remake` if it is sound (one apworld per
  game keeps players together), otherwise our own modelled on `oot_soh`.
- An in-game client that connects to an AP server, sends checks, receives and gives items,
  and handles deathlink, goal and reconnect resync. Its structure follows the SoH fork's
  client.
- Tests against a local AP server with two hidden slots.

## Phase 4: Archipelia

- An in-game Archipelia tab: join a lobby or connect to a plain AP server, with the
  randomizer options built in, the same as SoH.
- The game entry, options and YAML on the Archipelia side: ask the Archipelia lead
  (`coord lead archipelia`).
- The lobby client tested against `createFakeServer`, then end to end with the Archipelia
  app.

## Phase 5: release

- GitHub releases ship code and patches only, never game data. A README covers how to set
  up Triforce with your own dump and add Kaeporalia, with credits to Triforce, Kaepora,
  OotrR and Archipelago.
- The Archipelia release entry, like SoH's.
- The owner gets a visible test build at the end.
