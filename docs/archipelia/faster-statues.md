# Faster sliding blocks, for the statues too

The randomizer's setting "Faster sliding blocks" (`faster_blocks`) makes Link push and pull the plain blocks twice as fast.
Each pushed object has a `GameParameter/GrabMoveActorParam/<object>` file in its actor pack, with a `MoveSpeed` curve: how far
one step has come at each frame (`Data`, knots of a Hermite curve, and `MaxX`, the frames of the step). The randomizer halves
the frames in `Obj_MovableBox_A_01`, `_A_04` and `_A_05`, and in the packs of the blocks only.

Left slow by it, in frames a step (the plain block's is 44, 22 with the setting):

| Object | Frames | Ours |
|---|---|---|
| Amos statue (`Obj_AmosStatue_A_01`, also in the two `Enemy_Amos` packs) | 61 | 30.5 |
| Goron City's statue (takes `Obj_MovableBox_A_05`, from its own pack) | 53 | 26.5 |
| Gravestones, the Spirit Temple's mirror, the Forest Temple's turning floor, the Shadow Temple's bird statue, the ice blocks that slide | | as they are |

## What we do

With a seed's mod on whose `ootrr/settings.json` has `faster_blocks` true, `ap_statues.c` reads the four packs where the game
reads them, makes the curve twice as fast (`ap_push_curve.c`: half the frames, twice the slopes, the same end, so a statue
stops on the same spot; floats in place, so the file keeps its size) and keeps each as a copy the game opens
(`ap_filecopy.c`, as for `lizalfos-rooms.md`). A curve that is already that fast, or is not the one we know, is left alone.
Nothing is written into the seed, and a seed made before this works the same.

Log line at the start: `archipelia: the seed's faster blocks reach the statues too (4 of 4 files)`.

Measured in the game (build 94, one step of the pull): Amos statue 1.06 s without, 0.53 s with, the same 1.15 m a step; Goron
City's statue 0.44 s with (0.88 s by its 53 frames).

The Shadow Temple's bird statue is a capstan: it is turned by its handle, and its file has a push curve too (130 frames) that
does nothing. Halved, a turn took the same 2.1 s. Its turn follows an animation (`Capstan.module.ainb` in the global AI pack,
`AnimeDrivenMoveParam`), shared with the Forest Temple's floor, so it is left as it is.

Test: `tests/archipelia/push_curve_test.c` (run by `tests/test_archipelia_host.py`).
