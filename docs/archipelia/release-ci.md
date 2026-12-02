# Release CI: when a release becomes latest

Every release workflow creates the tag's release with `--latest=false` (`scripts/release_upload.sh`, the Archipelia
upload step of `release.yml`). A tag with a `-` is also a prerelease and is never made latest.

At the end of each release job (`linux-appimage.yml`, the Archipelia job of `release.yml`, and the Windows one when added)
`scripts/archipelia/release_mark_latest.sh <tag>` checks that the release holds every expected asset and then runs
`gh release edit <tag> --latest`. With assets still missing it exits 0 with a notice; the workflow that finishes last
marks it.

## Repository variables (Settings > Variables)

Space-separated asset names; an empty variable means that pipeline is off and nothing is expected from it.

| Variable | Meaning | Default |
|---|---|---|
| `EXPECT_LINUX` | files the Linux pipeline uploads (the AppImage, `triforce-linux.txt`) | empty: not expected |
| `EXPECT_WINDOWS` | files the Windows pipeline uploads | empty: not expected |
| `EXPECT_ARCHIPELIA` | files of the Archipelia pipeline | `ootrr.apworld ootrr.apworld.json ootrr.apworld.sigstore.json archipelia.json archipelia.json.sigstore.json` |

Set `EXPECT_LINUX` and `EXPECT_WINDOWS` to the exact asset names of those pipelines, or a release is marked latest by
whichever workflow ends first.
