# Prebuilt runtime DLLs (SDL2, SDL3, renhdrum)

`.gitignore` has `*.dll`, so a git checkout has no `third_party/sdl2/SDL2.dll`, `SDL3.dll` or
`third_party/renhdrum/renhdrum.dll`. `nx2/build.py` copies them beside the game only if they exist, so a build from a
checkout silently leaves them out. Upstream's release packer puts them in the tools release.

Before a build, stage them from the tools release (for example `X:/triforce-tools/v0.9.0/tools`):

    py -3 -I tools/archipelia/stage_prebuilt.py --tools <tools release folder> [--root <source root>]

- Copies the DLLs that exist in the tools release into the same paths under the source root (default: the repo root).
- Refuses if the release's `third_party/sdl2/VERSION.txt` differs from the checkout's.
- Prints what it copied and what it skipped; running it again changes nothing.
- **SDL3 with libusb.** The v0.9.0 tools release has no `SDL3.dll`, and its `SDL2.dll` is plain SDL 2.32.10, not the
  sdl2-compat that `VERSION.txt` names. libsdl's own Windows SDL3 zip is built without libusb, so it sees a Switch 2
  Pro Controller only as a raw "If_Hid" joystick that sends nothing. Over USB, SDL needs libusb to start it.
  - Use the build Brock makes: SDL 3.4.14 from source with `-DSDL_HIDAPI_LIBUSB=ON`, and `libusb-1.0.dll` from libusb
    1.0.30's own release. Pass Brock's `packages/modules/input/native/prebuilds/win32-x64` as `--sdl3 <folder>`.
  - The script checks both files against SHA-256 pins, refuses a mismatch, and copies both to `third_party/sdl2/`.
    `nx2/build.py` puts them beside the game.
  - SDL loads libusb by bare name, and the game's folder comes first in the search, so it is found there.
    `host/hos_sdl.c` loads SDL3 first (`HOS_SDL_VERSION=2` forces SDL2).
  - Checked on 2026-12-01: with both files beside the game, SDL lists the pad as gamepad "Nintendo Switch Pro
    Controller" (057E:2069) over USB.
  - Switch 2 pads work over USB only, not Bluetooth.
  - Licences: SDL is zlib, libusb is LGPL-2.1. A release ships libusb's licence and its source link with the DLL.
- renhdrum from source instead: `scripts/renhdrum.py build` (needs the pinned Rust and llvm-mingw). The staging script
  does not reimplement it.
- **SDL3 version (decided 2026-12-02, I-52).** The Windows release uses SDL **3.4.20**, as
  `third_party/sdl2/VERSION.txt` says. Brock's 3.4.14 build is not an official source, so CI builds SDL3 itself from
  libsdl's release tarball with `scripts/windows/build_sdl3.sh`, with `-DSDL_HIDAPI_LIBUSB=ON` and libusb 1.0.30's
  official headers and import lib. The result is kept in the `windows-parts` release by its recipe key
  (`docs/archipelia/release-ci.md`). `stage_prebuilt.py` still pins Brock's 3.4.14 build for local use.
