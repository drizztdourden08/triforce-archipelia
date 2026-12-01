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

## The release path (signed)

A `v*` tag push (the one semantic-release makes) starts the job `archipelia-world`, "Release (Archipelia)", in
`.github/workflows/release.yml`, the workflow and ref the Archipelia registry trusts. It:

1. downloads the pinned OOTRR Linux build from our mirror release and fails unless its size and SHA-256 match
   (`ootrr-pin.md`), and fetches the pinned commit of `ootrando/ootrr` into a bare checkout (no sibling repo);
2. runs `build_apworld.py ... --app-version <tag without v>`: the manifest gets `appVersion` and, per build, the file
   `ootrr-ap<archipelagoVersion>.apworld` (a copy of `ootrr.apworld`) and `bundle` `<file>.sigstore.json`; it also writes
   `archipelia.json`, the client kit's release entry (`format 1`, `game`, `module`, `worldVersion`, `minimumAp`,
   `direct: true`, `kit 0.3.0`, `appVersion`, `builds`; no `playerFile`, so the default `options` applies);
3. attests `ootrr.apworld` and `archipelia.json` with `actions/attest-build-provenance`, and saves the bundles as
   `ootrr.apworld.sigstore.json`, one copy per manifest bundle name, and `archipelia.json.sigstore.json`;
4. creates the tag's release if the builders have not, then `gh release upload --clobber`s everything in
   `build/archipelia-apworld/`: `ootrr.apworld`, `ootrr-ap<ver>.apworld`, `ootrr.apworld.json`, their bundles,
   `archipelia.json`, `archipelia.json.sigstore.json` and `archipelia-description.md`
   (`tools/archipelia/release-assets/`). There is no thumbnail (the kit treats it as optional).

The game ships `ootrr.apworld.json` and the files it names next to `ootrr.apworld` in `archipelia/`; with a signed manifest
the game reads `ootrr-ap<ver>.apworld` and its bundle, so staging a release build copies the manifest's `file` and `bundle`,
not only `ootrr.apworld`. The repository still needs the GitHub topics `archipelia-world` and `archipelia-direct`, set at
the daily sync. The registry's `games` entry for OOTRR is the Archipelia lead's (alignment page).
