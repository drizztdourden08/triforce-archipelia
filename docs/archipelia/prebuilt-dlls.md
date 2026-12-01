# Prebuilt runtime DLLs (SDL2, SDL3, renhdrum)

`.gitignore` has `*.dll`, so a git checkout has no `third_party/sdl2/SDL2.dll`, `SDL3.dll` or
`third_party/renhdrum/renhdrum.dll`. `nx2/build.py` copies them beside the game only if they exist, so a build from a
checkout silently leaves them out. Upstream's release packer puts them in the tools release.

Before a build, stage them from the tools release (for example `X:/triforce-tools/v0.9.0/tools`):

    py -3 -I tools/archipelia/stage_prebuilt.py --tools <tools release folder> [--root <source root>]

- Copies the DLLs that exist in the tools release into the same paths under the source root (default: the repo root).
- Refuses if the release's `third_party/sdl2/VERSION.txt` differs from the checkout's.
- Prints what it copied and what it skipped; running it again changes nothing.
- renhdrum from source instead: `scripts/renhdrum.py build` (needs the pinned Rust and llvm-mingw). The staging script
  does not reimplement it.
