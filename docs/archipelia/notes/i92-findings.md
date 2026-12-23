# I-92: GPU device lost in e2e25 (test build 56, v0.5.2): findings so far (Archipelia)

Status: cause NOT clear. No code fix. Logs and code read only; stopped at a handover.

## The 4 crashes (runs/e2e25/evidence)
In every log the NV checkpoints put the top and the bottom of the pipe on the SAME "recording ended" (z) marker of ring 0.
The GPU finished everything up to the end of one submission and never began the next one (gpu/vk/checkpoint_kinds.h:57,
"the next submission: its waits on the queue ... or its first commands").

| launch | lost at | marker before z | state |
|---|---|---|---|
| 2 (:27891) | frame 52033 | dispatch 53fcaee4dc45c6ee, write-backs, then empty r/z recordings | ~100 frames after a short play->loading->play (chest tool) |
| 3 (:5718) | frame 8662 | write-back diff pass + 5 pool write-backs | new game, ~5 s into play |
| 4 (:2370) | frame 3123 | draws b7914ae6/823bb6db/dc310f71, then empty r/z | title menu (19 draws a frame), at Continue |
| 5 (:5445) | frame 8306 | dispatch 171c34b2, two draws | Continue, ~64 frames into play |

So it is NOT the same program or pass. What the 4 share is the submission boundary and the timing (a scene load or its first frames).

## Not a regression in renderer code
- e2e24 ran build 55 = 7aca5c1 (e2e24/run1.err:1 "triforce v0.3.1-36-g7aca5c1"). e2e25 ran v0.5.2 = 4f373c4.
- `git diff --stat 7aca5c1 4f373c4` touches only gpu/vk/archipelia/lobby/* (I-90 leave), gpu/vk/pcache_gate.h (+1 line, an
  early closed check, harmless) and nx2/emit_pool.py (shutdown only, results unchanged). No replay, memory, sparse or present code changed.

## Facts found
- Both runs ran under heavy RAM pressure: "imports ahead paused: the PC's RAM is low" is in every log, e2e24 too.
  launch4: working set 162 MB, the game's memory 4303 MB committed with 38 MB in RAM. One vkQueueSubmit took 680.5 ms
  (launch4 ~:2283 "queue submit 680.5"), and stalled frames had 28k-42k page faults.
- "the game's own count 10572 of its 9809" (launch2 :27876) and "9990 of 9809" (launch5 :5428): over budget in 2 of 4.
- launch3 :5694 and launch5 (~:5418): just before the loss, a pool was imported in the foreground,
  "pool 0x105d...+0x40 imported ... as 0x105d000000..0x105e000000; not in the background: the GPU writes it".
  launch4 had no such import (it died at the title), so this import is not required for the loss.
- The device-lost memory line reads "the mirrors' piece binds: the submits wait for N, the semaphore not readable".
  launch3 adds "2 binds not made yet". Sparse binds go on dev.queue (gpu/vk/vk_memory.cpp:398, :7926, :8769;
  vk_texture.cpp:7169).
- Presents may run on a second queue (compute family): gpu/vk/vk_main.cpp:933 dev.present_queue. Checkpoints are read for
  dev.queue only (gpu/vk/vk_draw.cpp:8296-8299), so a fault in the present queue's work would look exactly like this.
- RX_VK_FAULT_INFO is off on NVIDIA by default (vk_draw.cpp:8272), so no faulting address was logged.
- Seed 771d77f6c36d: 4 crashes out of 4 times in play or entering it. Yet the old-seed save under the same 771d mod
  played 20+ min in launch2. e2e24 under 2f8f0791f89c played only short stretches (run1.err, 5760 presents). The long
  e2e24 session was under seed 2ecfc387224c (run1-prev.err, 808920 presents), mostly at the title. The seed link is weak evidence.

## Hypotheses, ranked
1. A GPU page fault on memory that is no longer there: imported guest memory (host-pointer imports) or a mirror's sparse
   piece, during a scene load when the game frees and maps memory under heavy paging. It fits: every loss is at a load,
   2 of 4 had foreground "GPU writes it" imports just before, launch3 had binds not made yet, and 2 of 4 were over budget.
2. Work on the presents' own queue (vk_main.cpp:933) or a sparse bind faults outside the checkpoints, which only cover
   dev.queue. It fits the clean z boundary in all 4.
3. Seed content (the 771d mod's RomFS) brings a model or effect whose program faults. It does not fit 4 different
   programs, or a loss at the title menu.

## Next hidden run (one launcher, same seed 771d, Continue of the slot_04 save, which died in about 1 s)
1. RX_VK_FAULT_INFO=1: get the faulting address (VK_EXT_device_fault) before the checkpoints. Compare it with the import
   ranges ("imported ... as 0x...") and the mirrors' sparse buffers in the log.
2. If that call does not return on NVIDIA: run A with the presents on dev.queue (find the knob in choose_present_queue,
   vk_main.cpp:1873); run B with mirrors in pieces off and imports ahead off (their RX_VK_ knobs in vk_memory.cpp).
   The run that stops the loss names the path.
3. Once with RAM freed (no other heavy jobs) and the same load. If the loss goes away, RAM pressure is the trigger and
   hypothesis 1 is the likely cause.

## The "can only link to Longshot" warning
It does not come from our code. It is OOTRR core's report (kaeporalia-refs/ootrando-ootrr/randomizer/core/src/ap/build.rs:182-189),
printed for any host other than Longshot, because OOTRR's own bridge reads Longshot's memory. We build with `--host nx2navi`
(gpu/vk/archipelia/ap_build.cpp:16) and send checks through our own in-game client, so the warning does not apply to us
and has nothing to do with the device loss. It is misleading in the Archipelia tab's build log: filter it or explain it
there (a separate item).
