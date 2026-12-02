"""The pinned git source trees of the deps folder (the "git" parts of pins.py): a shallow fetch of the commit, checked, no .git."""
import os
import shutil
import stat
import subprocess
import sys


def _writable(func, path, _exc):
    os.chmod(path, stat.S_IWRITE)
    func(path)


def fetch_tree(pin, dest):
    """pin's repo at pin["commit"] into dest. The commit is the pin: the fetch asks for that id and rev-parse HEAD must agree."""
    commit = pin["commit"]
    if os.path.exists(dest):
        shutil.rmtree(dest, onerror=_writable)
    os.makedirs(dest)

    def git(*args):
        return subprocess.run(["git", "-c", "advice.detachedHead=false", "-C", dest, *args], check=True,
                              capture_output=True, text=True).stdout.strip()
    git("init", "-q")
    git("fetch", "-q", "--depth", "1", pin["url"], commit)
    git("checkout", "-q", "--detach", "FETCH_HEAD")
    head = git("rev-parse", "HEAD")
    if head != commit:
        sys.exit("%s: fetched %s, the pin is %s" % (pin["url"], head, commit))
    shutil.rmtree(os.path.join(dest, ".git"), onerror=_writable)
