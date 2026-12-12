/* Archipelia: the randomizer's "Faster sliding blocks" for the statues Link pushes (docs/archipelia/faster-statues.md). The
   setting makes the plain blocks' step take half the time and leaves the Amos statues and Goron City's statue slow. With a
   seed on that has the setting, their files are read with the same change (ap_push_curve.h), as copies beside the game
   (ap_filecopy.h). The Shadow Temple's bird statue is turned by an animation, not by such a curve: it stays. */
#pragma once

/* At the start, once the mods are indexed, with a seed's mod on (seed is its key) */
void ap_statues_start(const char *seed);
