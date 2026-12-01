# Phase 0 findings (Triforce Archipelia)

Phase 0 read Triforce, OOTRR, our SoH fork, Kaepora and Mozencaz/OotrR (2026-11-30). The
details are in `docs/phase0/`; this page is the summary and the decisions.

| Note | What it covers |
|---|---|
| `phase0/triforce.md` | Triforce v0.9.0: layout, build (`nx2/make_game.py`), control pipe, game data access, menu |
| `phase0/ootrando-ootrr.md` | OOTRR (the randomizer Triforce ships): Rust, GPL-3.0, experimental Archipelago |
| `phase0/soh-parity.md` | 111-line checklist of what our SoH fork supports and how |
| `phase0/kaepora-ootrr.md` | Kaepora and Mozencaz/OotrR: licences, tables, what to reuse |
| `phase0/mod-vs-fork.md` | What a mod can do, and the smallest Triforce change set for SoH parity |

## What we learned

- **Triforce** already runs OOTRR from its launcher for single-player seeds (a RomFS mod).
  It has no runtime randomizer logic, no check detection and no game networking.
- **OOTRR** (`ootrando/ootrr`) has experimental Archipelago in its 0.9.0 nightlies: items go
  in through a mailbox event flow in RomFS, checks come out by polling game flags, foreign
  items get "X for Player" texts. Its game version (1.1.1) matches Triforce's accepted build.
- **A mod alone is not enough** for proper Archipelia support: nothing outside Triforce's
  source can add a menu tab, and the control pipe is a test tool.
- **SoH parity**, per the SoH lead: in-game Archipelia tab, lobby join, plain Archipelago
  server, DeathLink. No TrapLink, DamageLink or File Select menu. Own lobby client id.

## Decisions

- No second randomizer: keep OOTRR (owner, D-3).
- Fork Triforce, changes kept small and marked (owner, D-4).
- Design (`phase0/mod-vs-fork.md` section 5): game behaviour comes from OOTRR's Archipelago
  model; Triforce gets one host tick, a game-data header, a few option ids, one menu tab and
  build entries. Our code lives in `host/archipelia/`, `gpu/vk/archipelia/`, `tools/apworld/`,
  `docs/archipelia/`, `tests/archipelia/`. The 40-minute lift never changes.
- Copy only the SoH fork's own code; its community client and SoH base carry no licence (D-6).
- Mozencaz/OotrR's apworld and catalog are not used (D-2, superseded in part by the OOTRR choice).

## Open

- The owner's dump: not found on this machine (I-10).
- AP game identity: join OOTRR's game or publish our own (owner).
- Whether to offer our hooks to the Triforce Project (owner).
