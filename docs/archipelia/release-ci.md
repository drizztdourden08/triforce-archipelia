# Release CI in this fork

What a version tag publishes here, and the repository settings that decide it. The general release rules are in
[versioning.md](../versioning.md).

## Where upstream releases now (checked 2026-12-02, read-only)

- Source: `triforce/source` on `https://git.triforceproject.com`, tags only (`v0.9.1` newest), no releases.
- Releases: `triforce/downloads` on the same Forgejo, every one a prerelease. Each carries `TriforceSetup.exe`
  (`launcher/build.ps1`), `Triforce-Tools.zip`, `Triforce-Tools-code.zip`, `Triforce-Tools-base.zip`
  (`setup/pack_tools.ps1`, from a deps folder on the maintainer's PC) and `Triforce-<tag>-x86_64.AppImage`. They are
  made by hand, not by these GitHub workflows.
- There is no `hookshot-setup.txt` and no `builder-parts` release anywhere upstream. Those belonged to NotRexed/Hookshot,
  which is gone from GitHub (its API answers 404).

## The two pipelines

| Workflow | Builds | Fork-ready |
|---|---|---|
| `linux-appimage.yml` | `Triforce-<version>-x86_64.AppImage` and its update parts | yes: its parts go to this repository's `linux-parts` release (`scripts/linux/appimage.sh --base`), and it builds without an earlier setup list (only the play profile is skipped) |
| `windows-builder.yml` | the old Hookshot Builder setup (`HookshotBuilder.exe`, `hookshot-setup.txt`, parts in `builder-parts`) | no, see below |

The Windows builder cannot make a release players can use here:

1. Its parts list must reuse the Python, emsdk, CPM, wgpu-native and third_party parts of an earlier release's
   `hookshot-setup.txt` (`scripts/release_parts.py previous`, `scripts/make_setup_parts.py --reuse`). Upstream published
   those only on NotRexed/Hookshot, so there is nothing to copy or seed them from.
2. The setup it builds downloads from `NotRexed/Hookshot` by a fixed address (`builder/setup/setup.c`,
   `builder/HookshotBuilder/Updater.cs`), so a published copy would point players at a repository that is gone.
3. Upstream's Windows product is `TriforceSetup.exe` with the `Triforce-Tools` zips. No workflow builds those yet.

So on every run the Windows workflow is a build check: it builds the package and the Vulkan back end and keeps them as
workflow artifacts, looking for an earlier setup list only in this repository. A missing list fails the run only when
the release job would publish (a tag with `CI_RELEASE_WINDOWS` on).

## Repository variables

| Variable | When `true` | Setting here |
|---|---|---|
| `CI_RELEASE_LINUX` | on a version tag, the Linux workflow's *Release asset* job uploads the parts to `linux-parts` and the AppImage and `triforce-linux.txt` to the tag's release (making the release if it is first) | `true` |
| `CI_RELEASE_WINDOWS` | on a version tag, the Windows workflow's *Release assets* job uploads new parts to `builder-parts` and `HookshotBuilder.exe`, `hookshot-setup.txt` and the RecompLauncher zip to the tag's release | unset, until a Windows release this fork can serve exists (points 1 to 3 above) |

Unset or any other value means off. Both jobs use the run's own `GITHUB_TOKEN` (`contents: write`).

`RELEASE_TOKEN` (a secret, used by `release.yml`): a fine-grained personal access token for this repository with
`contents: write`, allowed past `main`'s branch protection. A tag pushed with the built-in `GITHUB_TOKEN` does not start
the Linux and Windows workflows, so without it a release made by `release.yml` gets no files.

## One-time steps (maintainer)

1. Repository variable `CI_RELEASE_LINUX` = `true`:
   `gh variable set CI_RELEASE_LINUX --body true --repo drizztdourden08/triforce-archipelia`
2. Leave `CI_RELEASE_WINDOWS` unset.
3. If `RELEASE_TOKEN` is not set yet: make the token above and `gh secret set RELEASE_TOKEN --repo drizztdourden08/triforce-archipelia`.
4. v0.1.0: re-run all jobs of its *Linux AppImage* run (Actions, the `v0.1.0` run, *Re-run all jobs*). The tag's
   workflow file already skips the missing NotRexed release, so the run now reaches *Release asset* and makes the
   `v0.1.0` release with the AppImage. Do not re-run the v0.1.0 *Windows builder* run: its workflow file at the tag still
   asks NotRexed/Hookshot and fails, and a tag is never moved. The next tag runs this fixed workflow.

No `builder-parts` release is to be made: there are no upstream parts to seed it from, and a Hookshot Builder release
would send players to NotRexed/Hookshot.

## When a release becomes latest

Every release workflow creates the tag's release with `--latest=false` (`scripts/release_upload.sh`, the Archipelia
upload step of `release.yml`). A tag with a `-` is also a prerelease and is never made latest.

At the end of each release job (`linux-appimage.yml`, the Archipelia job of `release.yml`, and the Windows one when added)
`scripts/archipelia/release_mark_latest.sh <tag>` checks that the release holds every expected asset and then runs
`gh release edit <tag> --latest`. With assets still missing it exits 0 with a notice; the workflow that finishes last
marks it.

### Its repository variables (Settings > Variables)

Space-separated asset names; an empty variable means that pipeline is off and nothing is expected from it.

| Variable | Meaning | Default |
|---|---|---|
| `EXPECT_LINUX` | files the Linux pipeline uploads (the AppImage, `triforce-linux.txt`) | empty: not expected |
| `EXPECT_WINDOWS` | files the Windows pipeline uploads | empty: not expected |
| `EXPECT_ARCHIPELIA` | files of the Archipelia pipeline | `ootrr.apworld ootrr.apworld.json ootrr.apworld.sigstore.json archipelia.json archipelia.json.sigstore.json` |

Set `EXPECT_LINUX` and `EXPECT_WINDOWS` to the exact asset names of those pipelines, or a release is marked latest by
whichever workflow ends first.
