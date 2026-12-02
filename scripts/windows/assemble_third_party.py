"""The prebuilt libraries of the deps folder's third_party: SDL2 (sdl2-compat), SDL3, libusb and their licenses, zbic.dll/.lib."""
import os
import shutil
import subprocess
import sys
import tarfile
import zipfile


def find(root, name):
    """the first file called name (case-insensitive) under root"""
    for r, _dirs, files in os.walk(root):
        for f in sorted(files):
            if f.lower() == name.lower():
                return os.path.join(r, f)
    sys.exit("%s is not in %s" % (name, root))


def sdl2_compat(zip_path, dest):
    """SDL2.dll out of the sdl2-compat release zip (matched by file name, whatever its folders)"""
    with zipfile.ZipFile(zip_path) as z:
        names = [n for n in z.namelist() if n.lower().rsplit("/", 1)[-1] == "sdl2.dll"]
        if len(names) != 1:
            sys.exit("%s: expected one SDL2.dll, found %s" % (zip_path, names))
        with z.open(names[0]) as src, open(os.path.join(dest, "SDL2.dll"), "wb") as out:
            shutil.copyfileobj(src, out)


def sdl3_license(tar_path, dest):
    """the SDL source tarball's LICENSE.txt, as SDL3-LICENSE.txt"""
    with tarfile.open(tar_path) as t:
        member = next((m for m in t.getmembers() if m.isfile() and m.name.count("/") == 1 and m.name.endswith("/LICENSE.txt")), None)
        if member is None:
            sys.exit("%s has no LICENSE.txt" % tar_path)
        with t.extractfile(member) as src, open(os.path.join(dest, "SDL3-LICENSE.txt"), "wb") as out:
            shutil.copyfileobj(src, out)


def sdl_folder(sdl2_zip, sdl3_tar, built, dest):
    """third_party/sdl2: SDL2.dll, SDL3.dll, libusb-1.0.dll (built by build_sdl3.sh) and the licenses (libusb is LGPL-2.1)"""
    os.makedirs(dest, exist_ok=True)
    sdl2_compat(sdl2_zip, dest)
    sdl3_license(sdl3_tar, dest)
    for name in ("SDL3.dll", "libusb-1.0.dll", "libusb-COPYING"):
        shutil.copyfile(find(built, name), os.path.join(dest, name))


def zbic(repo, llvm, dest):
    """zbic.dll and zbic.lib from the tracked third_party/zbic, as nx2/zbic.py builds the dll on the mingw host (static runtime)"""
    src = os.path.join(repo, "third_party", "zbic")
    os.makedirs(dest, exist_ok=True)
    subprocess.run([os.path.join(llvm, "bin", "clang.exe"), "--target=x86_64-w64-mingw32", "-fms-extensions", "-D_CRT_SECURE_NO_WARNINGS",
                    "-fuse-ld=lld", "-static", "-O2", "-shared", "-DZSTD_ZBIC_SUPPORT=1", "-I", src,
                    "-Wl,--out-implib," + os.path.join(dest, "zbic.lib"), "-o", os.path.join(dest, "zbic.dll"),
                    os.path.join(src, "zstd.c"), os.path.join(src, "zbic_api.c")], check=True)
    for f in ("zbic.dll", "zbic.lib"):
        if not os.path.getsize(os.path.join(dest, f)):
            sys.exit(f + " is empty")
