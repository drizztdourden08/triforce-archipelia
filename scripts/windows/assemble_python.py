"""The tools' Python of the deps folder: the PSF's NuGet package, the hash-locked wheels, stripped of what a build never uses."""
import os
import shutil
import subprocess
import sys
import zipfile

STRIP_DIRS = ("test", "idlelib", "ensurepip")


def unpack_nupkg(nupkg, dest):
    """the package's tools/ folder as dest (python.exe, python314.dll, DLLs/, Lib/ ...)"""
    root = os.path.abspath(dest)
    with zipfile.ZipFile(nupkg) as z:
        for info in z.infolist():
            if info.is_dir() or not info.filename.startswith("tools/"):
                continue
            target = os.path.abspath(os.path.join(dest, info.filename[len("tools/"):]))
            if os.path.commonpath([root, target]) != root:
                sys.exit("%s: %s leaves the folder" % (nupkg, info.filename))
            os.makedirs(os.path.dirname(target), exist_ok=True)
            with z.open(info) as src, open(target, "wb") as out:
                shutil.copyfileobj(src, out)
    if not os.path.isfile(os.path.join(dest, "python.exe")):
        sys.exit("%s has no tools/python.exe" % nupkg)


def install_wheels(lock, dest):
    """the lock's wheels (win_amd64, CPython 3.14, hashes required) into dest's Lib/site-packages, by the runner's pip"""
    site = os.path.join(dest, "Lib", "site-packages")
    os.makedirs(site, exist_ok=True)
    subprocess.run([sys.executable, "-m", "pip", "install", "--target", site, "--platform", "win_amd64",
                    "--python-version", "3.14", "--implementation", "cp", "--only-binary", ":all:",
                    "--require-hashes", "--no-deps", "--no-compile", "--disable-pip-version-check", "-r", lock], check=True)


def strip(dest):
    """Lib/test, Lib/idlelib, Lib/ensurepip and every __pycache__"""
    for root, dirs, _files in os.walk(dest):
        for d in list(dirs):
            if d == "__pycache__" or (d in STRIP_DIRS and os.path.basename(root) == "Lib"):
                shutil.rmtree(os.path.join(root, d))
                dirs.remove(d)


def assemble(nupkg, lock, dest):
    unpack_nupkg(nupkg, dest)
    install_wheels(lock, dest)
    strip(dest)
