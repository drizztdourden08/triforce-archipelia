/* Archipelia: how many places of a BYML file point at a container (array or dictionary). A container two actors share is
   one set of bytes, so a change made in it reaches both. Read with bounds. */
#pragma once
#include <stddef.h>
#include <stdint.h>

/* For each of the k container offsets offs[i], the number of references to it from the root and every container below it
   (each container is walked once) into counts[i]. 1 walked, 0 not a BYML file or a node out of bounds */
int ap_byml_refs(const uint8_t *d, size_t n, const uint32_t *offs, int k, int *counts);
