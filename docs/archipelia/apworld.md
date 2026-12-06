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
entry in `builds` per tested Archipelago version, 0.6.7 and 0.6.8: `archipelagoVersion`, `file`, `sha256`, `size`. There is no
`bundle`. The versions are `ARCHIPELAGO_VERSIONS` in `build_apworld.py`. `maximumAp` is written only when a world declares a
maximum (ours does not).

The Archipelago version is a minimum: the world needs Archipelago 0.6.7 or newer, and is tested on 0.6.7 and 0.6.8. The
builds are information, never a cap. Every build is the same apworld; `build_apworld.py` stops when a tested version is
below the world's `minimum_ap_version`. 0.6.8 was checked against 0.6.7 (`worlds/Files.py` is identical, and the
Archipelago API the world source uses is unchanged).

The game reads the lobby's engine version (`lobby.info.reply` `engine.ap`, asked before `hello`, also when resuming a saved
seat) and declares that version in `hello`, whatever it is, as long as it is at or above `minimumAp` (and at or below
`maximumAp` when the manifest has one); the lobby server requires the declared version to equal its engine
(`X:/archipelia/packages/lobby-protocol/README.md`, rule 6, `version-mismatch`) and checks the world's own
`minimum_ap_version` and `maximum_ap_version`. The world and the proof are those of the newest build not newer than the
engine (0.6.9 sends the 0.6.8 build). Below the minimum the join fails naming it. The rules are in
`gpu/vk/archipelia/lobby/lobby_versions.h`, `lobby_sessionmessages.cpp` (`EngineProblem`) and `lobby_worldproof.cpp`
(`LoadBundledBuilds`).

## Stage it

`third_party/archipelia-apworld/` is git-ignored. `nx2/build.py` copies the two files from it into `<out>/archipelia/` when
they exist, the way it copies SDL3. The build never runs OOTRR.

A local build stages whatever is in that folder. Run `py -3 -I tools/archipelia/fetch_release_world.py --tag v<ver>` first to
get the signed world of a release tag (the assets listed below, checked against the manifest's size and sha256). A dev world
from `build_apworld.py` stays unsigned (unlisted).

## Why it is unsigned

A Sigstore bundle is the GitHub attestation of the file, made only by a release workflow. A local build has none, so the
world is "unlisted" on the lobby server: the host must allow unlisted worlds and consent to this one.

## The release path (signed)

A `v*` tag push (the one semantic-release makes) starts the job `archipelia-world`, "Release (Archipelia)", in
`.github/workflows/release.yml`, the workflow and ref the Archipelia registry trusts. It:

1. downloads the pinned OOTRR Linux build from our mirror release and fails unless its size and SHA-256 match
   (`ootrr-pin.md`), and fetches the pinned commit of `ootrando/ootrr` into a bare checkout (no sibling repo);
2. runs `build_apworld.py ... --app-version <tag without v>`: the manifest gets `appVersion` and, per build, the file
   `ootrr-ap<archipelagoVersion>.apworld` (a copy of `ootrr.apworld`, for 0.6.7 and 0.6.8) and `bundle` `<file>.sigstore.json`; it also writes
   `archipelia.json`, the client kit's release entry (`format 1`, `game`, `module`, `worldVersion`, `minimumAp`,
   `direct: true`, `kit 0.3.0`, `appVersion`, `builds`; no `playerFile`, so the default `options` applies);
3. attests `ootrr.apworld` and `archipelia.json` with `actions/attest-build-provenance`, and saves the bundles as
   `ootrr.apworld.sigstore.json`, one copy per manifest bundle name, and `archipelia.json.sigstore.json`;
4. creates the tag's release if the builders have not, then `gh release upload --clobber`s everything in
   `build/archipelia-apworld/`: `ootrr.apworld`, `ootrr-ap<ver>.apworld`, `ootrr.apworld.json`, their bundles,
   `archipelia.json`, `archipelia.json.sigstore.json`, `archipelia-description.md` and `archipelia-thumbnail.png`
   (`tools/archipelia/release-assets/`; the thumbnail is original art, 1024x1024, within the kit's limits: square PNG,
   at most 1024 px and 1 MB).

The game ships `ootrr.apworld.json` and the files it names next to `ootrr.apworld` in `archipelia/`; with a signed manifest
the game reads `ootrr-ap<ver>.apworld` and its bundle, so staging a release build copies the manifest's `file` and `bundle`,
not only `ootrr.apworld`. The repository still needs the GitHub topics `archipelia-world` and `archipelia-direct`, set at
the daily sync. The registry's `games` entry for OOTRR is the Archipelia lead's (alignment page).
