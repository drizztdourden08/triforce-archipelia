# The OOTRR apworld

Lobby mode sends the game's `ootrr.apworld` to the lobby. The client reads the builds manifest `ootrr.apworld.json` in
the game folder's `archipelia/` folder (`gpu/vk/archipelia/lobby/lobby_worldproof.cpp`). Without both files lobby mode
stops with "The builds manifest ootrr.apworld.json is missing".

## Make it

The source is the pinned OOTRR commit (`docs/archipelia/ootrr-pin.md`, `7de5a22`) and its pinned `ootrr.exe`:

    py -3 -I tools/archipelia/build_apworld.py --src X:/kaeporalia-refs/ootrando-ootrr --commit 7de5a22 \
        --ootrr <unpacked ootrr.exe> --out third_party/archipelia-apworld

It unpacks `archipelago/ootrr` and `tools/build_apworld.py` with `git archive` into a temporary folder, runs OOTRR's own
packer, and writes `ootrr.apworld` and `ootrr.apworld.json` to `--out`. It can be run again.

Manifest fields: `game`, `module` (`ootrr`), `worldVersion` and `minimumAp` (from the apworld's `archipelago.json`), and one
entry in `builds`: `archipelagoVersion` (the apworld's `minimum_ap_version`, which must equal the version the client runs,
`kArchipelagoVersion` in `lobby_port.cpp`), `file`, `sha256`, `size`. There is no `bundle`.

## Stage it

`third_party/archipelia-apworld/` is git-ignored. `nx2/build.py` copies the two files from it into `<out>/archipelia/` when
they exist, the way it copies SDL3. The build never runs OOTRR.

## Why it is unsigned

A Sigstore bundle is the GitHub attestation of the file, made only by a release workflow. A local build has none, so the
world is "unlisted" on the lobby server: the host must allow unlisted worlds and consent to this one.

A signed release needs the apworld built in CI (the same script), `actions/attest-build-provenance` on it, the bundle saved
as `ootrr.apworld.sigstore.json`, `bundle` set in the manifest, and the world registered in Archipelia (board item I-6).
