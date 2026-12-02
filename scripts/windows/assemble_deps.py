"""Build the deps folder setup/pack_tools.ps1 packs (-Deps), from the fetched official files and the built parts (I-52).

    python -I scripts/windows/assemble_deps.py <deps> --fetched <dir> --built <dir>

--fetched: what scripts/windows/fetch_deps.py wrote (files under their download names). --built: the compiled parts
(build_ffmpeg.sh's <name>/ folder and build_sdl3.sh's output, anywhere under it). <deps> must be empty or new. Result:
  llvm-mingw/            the Windows toolchain, unpacked as it came
  python/                the PSF's CPython 3.14 with the hash-locked wheels (Lib/test, idlelib, ensurepip, __pycache__ removed)
  cpm/                   the Vulkan, SPIR-V and VMA headers at their pinned commits, ffmpeg/<name>/ (built)
  wgpu-native/           empty: no wgpu-native yet, so nx2/build.py builds the game without the fallback renderer (Vulkan only)
  third_party/sdl2/      SDL2.dll, SDL3.dll, libusb-1.0.dll, the licenses;  third_party/zbic/  zbic.dll, zbic.lib
  renhdrum-rust/         empty: pack_tools.ps1 fills it with its pinned Rust
Needs git on PATH, and the runner's Python with pip.
"""
import argparse
import importlib.util
import os
import shutil
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))


def load(name):
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, name + ".py"))
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m


pins = load("pins")
assemble_git = load("assemble_git")
assemble_python = load("assemble_python")
third = load("assemble_third_party")


def fetched(folder, name):
    path = os.path.join(folder, pins.PARTS[name]["url"].rsplit("/", 1)[-1])
    if not os.path.isfile(path):
        sys.exit("%s is not fetched: %s is missing (scripts/windows/fetch_deps.py)" % (name, path))
    return path


def llvm_mingw(zip_path, deps):
    """the toolchain's top folder becomes llvm-mingw/, its files untouched"""
    tmp = os.path.abspath(os.path.join(deps, "_llvm"))
    with zipfile.ZipFile(zip_path) as z:
        for n in z.namelist():
            if os.path.commonpath([tmp, os.path.abspath(os.path.join(tmp, n))]) != tmp:
                sys.exit("%s: %s leaves the folder" % (zip_path, n))
        z.extractall(tmp)
    shutil.move(os.path.join(tmp, pins.PARTS["llvm-mingw-windows"]["folder"]), os.path.join(deps, "llvm-mingw"))
    shutil.rmtree(tmp)


def ffmpeg(built, deps):
    """the built FFmpeg folder (the one holding lib/avcodec.lib) into cpm/ffmpeg/ under its own name"""
    src = os.path.dirname(os.path.dirname(third.find(built, "avcodec.lib")))
    if "linux" in os.path.basename(src).lower():
        sys.exit("%s: nx2/build.py skips a package with 'linux' in its name" % src)
    shutil.copytree(src, os.path.join(deps, "cpm", "ffmpeg", os.path.basename(src)))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("deps")
    ap.add_argument("--fetched", required=True)
    ap.add_argument("--built", required=True)
    a = ap.parse_args()
    deps = os.path.abspath(a.deps)
    if os.path.exists(deps) and os.listdir(deps):
        sys.exit("%s is not empty" % deps)
    os.makedirs(deps, exist_ok=True)
    llvm_mingw(fetched(a.fetched, "llvm-mingw-windows"), deps)
    print("llvm-mingw", flush=True)
    assemble_python.assemble(fetched(a.fetched, "python-nupkg"), os.path.join(HERE, "python-wheels.lock"), os.path.join(deps, "python"))
    print("python", flush=True)
    for name, pin in pins.PARTS.items():
        if pin["kind"] == "git":
            assemble_git.fetch_tree(pin, os.path.join(deps, *pin["dest"].split("/")))
            print(name, flush=True)
    ffmpeg(a.built, deps)
    sdl = os.path.join(deps, "third_party", "sdl2")
    third.sdl_folder(fetched(a.fetched, "sdl2-compat"), fetched(a.fetched, "sdl3-src"), a.built, sdl)
    third.zbic(REPO, os.path.join(deps, "llvm-mingw"), os.path.join(deps, "third_party", "zbic"))
    os.makedirs(os.path.join(deps, "wgpu-native"))
    os.makedirs(os.path.join(deps, "renhdrum-rust"))
    print("assembled", deps)
    return 0


if __name__ == "__main__":
    sys.exit(main())
