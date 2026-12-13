# Songs from the song sheet

With the ocarina out, hold ZL for the game's song sheet, pick a song and press A: a learned song plays at once, as if its
notes had just been played right. Nothing to turn on.

It works wherever the game opens the sheet: in the field, and where an event asks for a song. Anything else stays the
game's: a song not learned, or the sheet out of reach (a lesson, a minigame). A place that forbids a song refuses it after
it was played, as always. The game used A to play a learned song's notes as an example; A no longer does that.

## How the game does it, and where we come in

Found by reading the game's code (the supported build). The screen is `UIOcarinaScreen`, the ocarina's state is
`OcarinaMgr` (the singleton at `0x84eb7648`).

| Step | The game's | Ours (`host/archipelia/ap_songsheet.c`) |
| --- | --- | --- |
| A on the sheet | `832b4af0`, the sheet's input: the selection is the GameData value `0x8566048e` (0 to 12), the learned flags are at `+0x264` | `hos_ap_song_sheet` takes A and keeps the id |
| The sheet closes | `Sequence/Ocarina` keeps it open while ZL is held (Right in the other layout), asked of `8077d3c0` | `hos_ap_song_held`: no button reads held, by the function's own path for no controller, until the sheet is closed. The flow closes it and undoes its pause |
| The notes of a frame | `832b4df0`, once the display mode (`+0x278`) is 0 again for 12 frames | `hos_ap_song_notes`: calls the judge with the id, in place of this frame's notes |
| The judge | `832b6e20` asks `832b7400` (field, kind 1 at `+0x230`) or `832b7600` (event, kind 3), then writes the result (`+0x114` = 1) and the song (`+0x220`) | `hos_ap_song_known`: the recogniser answers with the id, once |
| The staff's flash | An event (kind 3) goes on once the staff has flashed the right song's notes, asked of `833d2b30` by the frame after a right song (`832b2690`), or after 360 frames | `hos_ap_song_flashed`: the sheet's song left no notes, so no flash runs: it is over. Without this every event song from the sheet waited 6 seconds |
| After | The playback and the effect; events read the same result and song | nothing |

No button is pressed and no note is faked. The chosen song is dropped when the ocarina starts over, is put away or goes to
another display before it was handed over. The sheet's A prompt (`834133e0`) reads "Play this song", a text of our own: none of the game's
messages fits in every language (`BringAlong` is "Play" in English, "Attirer" in French). The prompt is a message object
(the lookup `80a8afe0` fills it: the text's address, its byte count, an attribute word) handed to the text setter
`80a87d10`; our call sits before that setter and points the object at our text, kept in guest memory of our own, so the game's
messages (`PlayExample` is used elsewhere) are not touched. The messages of `LayoutMsg/Ocarina_00` are UTF-8 (encoding byte 0).

Song ids: 0 Zelda's Lullaby, 1 Epona's, 2 Saria's, 3 the Sun's, 4 of Time, 5 of Storms, 6 Minuet, 7 Bolero, 8 Serenade,
9 Requiem, 10 Nocturne, 11 Prelude, 12 the Scarecrow's, 13 none.

## The code

`ap_songsheet.c` (the calls), `ap_songrule.h` (when A is taken; `tests/archipelia/songrule_test.c`), `ap_songtrace.c` (the
trace). The calls are put in by `patch_song_sheet` of `nx2/oot_patches.py`, which warns when it does not find all ten
places.

`HOS_AP_SONG_TRACE=1` logs the sheet opened and closed, the selection, A taken or left to the game and why, the song handed
over and the judge's result, and a song dropped and why:

    archipelia song trace: sheet opened (display mode 0 -> 1, ocarina kind 1)
    archipelia song trace: selected 3 SunSong, learned
    archipelia song trace: A taken on 3 SunSong (ocarina kind 1)
    archipelia song trace: sheet closed (display mode 1 -> 0, ocarina kind 1)
    archipelia song trace: melody 3 SunSong handed to the judge: result 1, played 3
