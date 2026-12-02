# OOTRR pin

The launcher and the in-game Archipelia client run one pinned OOTRR release (`launcher/Logic/Randomizer/Ootrr.cs`).

- Version: `0.9.0-nightly.20261130.35`
- Source: commit `7de5a2238233d6962d606f86af508dfd434f6bdd`, OOTRR branch `nightly-builds/0.9.0-nightly.20261130.35`
  (release page: https://github.com/ootrando/ootrr/releases/tag/nightly-build)
- Why this one: its exe has `ap-build` and `ap-bridge` and accepts `--host nx2navi`.

| System | File | Size (bytes) | SHA-256 |
|---|---|---|---|
| Windows | `OOTRR-0.9.0-nightly.20261130.35-windows-x64-portable.zip` | 6153075 | `425e887c2989b71a410b7f524341a3e058a35496c8be1049745a9e334c05055d` |
| Linux | `OOTRR-0.9.0-nightly.20261130.35-linux-x86_64.tar.gz` | 6027104 | `012dbe68bf4f5687084f2b906588901e77f4eea704b73af3fc48eed9f67a92de` |

Both match OOTRR's `SHA256SUMS.txt` for that build.

## Mirror

Download base: `https://github.com/drizztdourden08/triforce-archipelia/releases/download/ootrr-0.9.0-nightly.20261130.35`
(`Ootrr.MirrorBase`; the `TRIFORCE_OOTRR_URL` override still replaces it).

OOTRR publishes its nightlies under one rotating tag (`nightly-build`) whose files are replaced every night, so a pinned
size and hash would stop matching within a day. The two files above are copied unchanged to our own release, whose tag
never moves. `Ootrr.Repo` still names OOTRR for credit and source; the launcher checks size and SHA-256 before it
unpacks anything.

## Moving the pin

Download the new release files, take size and SHA-256 from the files on disk, update `Ootrr.cs`, `gpu/vk/archipelia/ap_ootrr_pin.h` and the launcher test
(`Tests.Randomizer.cs`, `RandoNames`), upload the files to a new `ootrr-<version>` release of ours, and update this page.
`Game.Play` hands the unpacked `ootrr.exe` to the game as `ARCHIPELIA_OOTRR_EXE`. The game also finds it alone: with the variable unset or empty it looks for `<game>/randomizer/ootrr/<version>/ootrr(.exe)` and uses it when its `.triforce-ootrr` stamp holds the pinned SHA-256 for the system (`gpu/vk/archipelia/ap_ootrr.cpp`), so a direct start of Triforce.exe works. The pin is also in `gpu/vk/archipelia/ap_ootrr_pin.h`: change it there too. The launcher installs OOTRR at the end of a game build or update (`Backend.EnsureOotrr`).
