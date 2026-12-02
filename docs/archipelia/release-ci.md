# Release CI in this fork

What a version tag publishes here, and the repository settings that decide it. The general release rules are in
[versioning.md](../versioning.md).

## How upstream releases (checked 2026-12-02, read-only)

- Source: `triforce/source` on `https://git.triforceproject.com`, tags only.
- Releases: `triforce/downloads` on the same Forgejo. Each carries `TriforceSetup.exe`, `Triforce-Tools.zip`,
  `Triforce-Tools-code.zip`, `Triforce-Tools-base.zip` and `Triforce-<tag>-x86_64.AppImage`. The maintainer makes them
  by hand, from a deps folder on his PC. No upstream workflow builds them.
- The old Hookshot Builder pipeline (`HookshotBuilder.exe`, `hookshot-setup.txt`, the `builder-parts` release) is gone.
  It belonged to NotRexed/Hookshot, which no longer exists on GitHub. This fork deleted `windows-builder.yml`.

## The three pipelines

A tag `vX.Y.Z` (made by `release.yml`) starts all three. Each uploads its files to the tag's release. The first one
to finish creates the release, with `--latest=false` (see "When a release becomes latest").

| Pipeline | Workflow | Uploads to the tag's release |
|---|---|---|
| Linux AppImage | `linux-appimage.yml` | `Triforce-<tag>-x86_64.AppImage`, `triforce-linux.txt`. Its update parts go to `linux-parts`. |
| Windows release | `windows-release.yml` | `TriforceSetup.exe`, `Triforce-Tools.zip`, `Triforce-Tools-code.zip`, `Triforce-Tools-base.zip`. |
| Archipelia apworld | `release.yml` | `ootrr.apworld` and its signature files, `archipelia.json` and its signature. |

### Windows release

The launcher finds its files by asset name on the release itself (`Release.Parse`). So the four files must keep
upstream's exact names, must not carry the version in the name, and must be assets of the version release. A GitHub
asset cannot point into another release.

`windows-release.yml` runs on pushes to `main`, on `v*` tags, on pull requests that touch its scripts, and on
`workflow_dispatch`. Its jobs:

1. `win-deps` (Linux): builds the deps we compile, FFmpeg with dav1d and SDL3 with libusb, or takes them from
   `windows-parts`.
2. `tools` (Windows): downloads each pinned official dep, lays out the deps folder, adds upstream's play profile,
   packs the tools zips with `setup/pack_tools.ps1 -Tag <tag>`, builds the launcher with `launcher/build.ps1`
   (`TriforceVersion` is the tag), and runs `scripts/windows/check_player_build.ps1` on the zip. That script unpacks
   the zip and builds with the tools' own Python and compiler, with no game.
3. The Vulkan check: builds `triforce_vk.dll`.
4. `release` (a `v*` tag, with `CI_RELEASE_WINDOWS` set to `true`): puts new parts in `windows-parts`, uploads the four
   files, and runs `release_mark_latest.sh`.

The tools' `base.list` must stay the same from release to release. The launcher keeps a base by file size and
SHA-256, so identical bytes mean players download only the code part (about 17 MB) on an update, not 274 MB. That is
why compiled deps are stored by the hash of their recipe and reused. The tools job warns when the base id changes.

### `windows-parts` and `linux-parts`

Both are prereleases that are never latest. They hold build inputs, not what players download.

- `windows-parts` holds `TriforceWin-<part>-<key>.zip` and a `.sha256` file for each. The key is the recipe hash
  (the part's build script, `scripts/windows/pins.py`, the llvm-mingw pin). `scripts/windows/windows_parts.py`
  has `key`, `get` and `put`. It never uploads a name that is already there. Only the tag's release job writes it, so
  a pull request cannot change it. `wgpu-native` is not a part: it is deferred, and the game uses Vulkan only
  without it.
- `linux-parts` holds the AppImage's update parts (`scripts/linux/publish_parts.sh`).

### Upstream's play profile

The packer wants the profile files (`hot_funcs.txt`, `hookshot_pieces.prof`, `pipeline_states.bin`, and the rest).
`scripts/archipelia/upstream_profile.py` takes them from one pinned upstream `Triforce-Tools-code.zip` (URL, size,
SHA-256), and refuses any other path in it. They are lists of addresses and draw state, with no game code or assets.
Re-pin it at each rebase (`docs/REBASE.md`).

## Repository variables

Settings > Variables. Unset or any other value than `true` means off.

| Variable | Meaning | Setting here |
|---|---|---|
| `CI_RELEASE_LINUX` | `true`: on a tag, the Linux job uploads the parts to `linux-parts` and the AppImage and `triforce-linux.txt` to the release | `true` |
| `CI_RELEASE_WINDOWS` | `true`: on a tag, the Windows `release` job uploads new parts to `windows-parts` and the four files to the release | `true` once the first run works (one-time steps) |
| `EXPECT_LINUX` | space-separated asset names the Linux pipeline uploads; empty means not expected | `triforce-linux.txt` |
| `EXPECT_WINDOWS` | the same for the Windows pipeline | `TriforceSetup.exe Triforce-Tools.zip Triforce-Tools-code.zip Triforce-Tools-base.zip` |
| `EXPECT_ARCHIPELIA` | the same for the Archipelia pipeline | default: `ootrr.apworld ootrr.apworld.json ootrr.apworld.sigstore.json ootrr-ap0.6.7.apworld ootrr-ap0.6.7.apworld.sigstore.json ootrr-ap0.6.8.apworld ootrr-ap0.6.8.apworld.sigstore.json archipelia.json archipelia.json.sigstore.json` |

The AppImage's name holds the tag, and a variable cannot. Name `triforce-linux.txt` in `EXPECT_LINUX` (it is
uploaded with the AppImage); name the AppImage too only if you update the variable at each release.

The release jobs use the run's own `GITHUB_TOKEN` (`contents: write`).

`RELEASE_TOKEN` (a secret, used by `release.yml`): a fine-grained personal access token for this repository with
`contents: write`, allowed past `main`'s branch protection. A tag pushed with the built-in `GITHUB_TOKEN` does not
start the other workflows, so without it a release gets no files.

## When a release becomes latest

The launcher asks for `releases/latest`. It must never see a release that is still missing files.

- Every pipeline creates the release with `--latest=false`. A tag with a `-` is also a prerelease and is never
  made latest.
- At the end of each release job, `scripts/archipelia/release_mark_latest.sh <tag>` checks that the release holds
  every asset named in `EXPECT_LINUX`, `EXPECT_WINDOWS` and `EXPECT_ARCHIPELIA`. If all are there, it runs
  `gh release edit <tag> --latest`. If some are missing, it exits 0 with a notice, and the pipeline that finishes
  last marks it.
- A pipeline whose `EXPECT_*` is empty is not waited for. Set the variables to the exact names, or the first
  workflow to end marks the release latest.

## License and sources

The Windows release ships these files, so keep their license files in the zips:

- FFmpeg (LGPL-2.1+, built without `--enable-gpl`) and dav1d (BSD-2). They are static libs in the tools.
- libusb (LGPL-2.1), a dll beside SDL3.
- unicorn (GPL-2.0), one of the Python wheels.
- SDL (zlib), llvm-mingw (Apache-2.0 with LLVM exception), Python (PSF-2.0).

The release notes link the sources: the tag's source archive, `ffmpeg.org`, libusb's release, and the PyPI sdists.
This fork is GPL-3.0-or-later, as upstream is. No game files, keys or firmware are in any release. The profile files
and the smoke build contain and use none.

`TriforceSetup.exe` is unsigned, as upstream's is, so Windows SmartScreen warns on first run.

## One-time steps (maintainer)

1. `RELEASE_TOKEN`, if not set yet: make the token above, then
   `gh secret set RELEASE_TOKEN --repo drizztdourden08/kaeporalia`.
2. `gh variable set CI_RELEASE_LINUX --body true --repo drizztdourden08/kaeporalia`.
3. Run `windows-release.yml` once with `workflow_dispatch` on `main`. It makes artifacts only and fills no
   `windows-parts`, because the release job is off without a tag.
4. `gh variable set CI_RELEASE_WINDOWS --body true --repo drizztdourden08/kaeporalia`, then set `EXPECT_LINUX`
   and `EXPECT_WINDOWS` as in the table.
5. The next release tag builds and attaches everything. The first one creates `windows-parts`. A tag is never moved,
   and a finished release is never re-run.
6. The owner's test: install from the release's `TriforceSetup.exe` and build with his own dump.
