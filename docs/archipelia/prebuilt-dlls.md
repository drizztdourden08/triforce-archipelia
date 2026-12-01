# Prebuilt runtime DLLs (SDL2, SDL3, renhdrum)

`.gitignore` has `*.dll`, so a git checkout has no `third_party/sdl2/SDL2.dll`, `SDL3.dll` or
`third_party/renhdrum/renhdrum.dll`. `nx2/build.py` copies them beside the game only if they exist, so a build from a
checkout silently leaves them out. Upstream's release packer puts them in the tools release.

Before a build, stage them from the tools release (for example `X:/triforce-tools/v0.9.0/tools`):

    py -3 -I tools/archipelia/stage_prebuilt.py --tools <tools release folder> [--root <source root>]

- Copies the DLLs that exist in the tools release into the same paths under the source root (default: the repo root).
- Refuses if the release's `third_party/sdl2/VERSION.txt` differs from the checkout's.
- Prints what it copied and what it skipped; running it again changes nothing.
- **SDL3.** The v0.9.0 tools release has no `SDL3.dll`, and its `SDL2.dll` is plain SDL 2.32.10, not the sdl2-compat
  that `VERSION.txt` names. Without SDL3 the game runs on SDL2, which knows no Switch 2 controller. Add
  `--sdl3 <zip>` with libsdl's own release zip, pinned in the script:
  `https://github.com/libsdl-org/SDL/releases/download/release-3.4.20/SDL3-3.4.20-win32-x64.zip`, 1,166,032 bytes,
  SHA-256 `368bed8b24e44ad9ea372990814f2343fcfb9e468abb7f8f4a3bc146c7304752`, zlib license. The script checks size and
  hash, refuses any other zip, and copies its `SDL3.dll` to `third_party/sdl2/`. `host/hos_sdl.c` loads SDL3 first
  (`HOS_SDL_VERSION=2` forces SDL2). On this machine the zip is at `X:/triforce-tools/sdl3/3.4.20/`.
- renhdrum from source instead: `scripts/renhdrum.py build` (needs the pinned Rust and llvm-mingw). The staging script
  does not reimplement it.
