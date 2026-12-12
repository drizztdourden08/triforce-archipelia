/* Archipelia: a pushed object's speed curve, made twice as fast. Each object Link pushes or pulls has a
   GrabMoveActorParam (a small BYML file) whose MoveSpeed is a Hermite curve of one step: Data holds its knots, four floats
   each (the frame, the part of the step done, the slopes before and after), and MaxX the frames the step takes. Half the
   frames with twice the slopes is the same step in half the time, ending on the same spot: what the randomizer's "Faster
   sliding blocks" does to the plain blocks. Every value is a float in place, so the file keeps its size. */
#pragma once
#include <stddef.h>
#include <stdint.h>

/* In the param file d (n bytes), whose step takes `frames` in the game as it ships: 1 made faster, 0 it already takes half of
   that (the seed did it), -1 left alone (not such a file, or another curve): the reason in why */
int ap_push_curve(uint8_t *d, size_t n, float frames, char *why, size_t cap);
