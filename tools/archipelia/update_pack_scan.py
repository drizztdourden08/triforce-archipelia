"""Walk a game folder by the rules and compare two of them by content (size first, then SHA-256). Read-only."""
import hashlib
import os

import update_pack_rules as rules


def walk(root):
    """(included, unclassified) relative paths ("/") of a folder; excluded directories are not entered"""
    included, unknown = [], []
    for base, dirs, files in os.walk(root):
        rel_base = os.path.relpath(base, root).replace(os.sep, "/")
        rel_base = "" if rel_base == "." else rel_base
        dirs[:] = [d for d in dirs if not rules.excluded_dir((rel_base + "/" + d).lstrip("/"))]
        for f in files:
            rel = (rel_base + "/" + f).lstrip("/")
            kind, _ = rules.classify(rel)
            if kind == "include":
                included.append(rel)
            elif kind is None:
                unknown.append(rel)
    return sorted(included), sorted(unknown)


def _sha(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.digest()


def same(a, b):
    """Whether two files have the same bytes: sizes first, a hash only when they match"""
    return os.path.getsize(a) == os.path.getsize(b) and _sha(a) == _sha(b)


def compare(new, old):
    """(changed, added, gone) relative paths: new's included files against old's"""
    new_files, _ = walk(new)
    old_files, _ = walk(old)
    changed, added = [], []
    for rel in new_files:
        o = os.path.join(old, rel)
        if not os.path.isfile(o):
            added.append(rel)
        elif not same(os.path.join(new, rel), o):
            changed.append(rel)
    have = {r.lower() for r in new_files}
    return changed, added, [r for r in old_files if r.lower() not in have]


def group_unclassified(paths):
    """{shown name: file count}: a root file by name, deeper ones by their first two path parts"""
    out = {}
    for p in paths:
        key = "/".join(p.split("/")[:2])
        out[key] = out.get(key, 0) + 1
    return out
