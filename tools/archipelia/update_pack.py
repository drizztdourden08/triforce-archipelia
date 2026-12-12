"""Make an update pack: only the files of a built Triforce folder that differ from a player's folder, plus the scripts
that apply it and go back. Run: python -I tools/archipelia/update_pack.py --new <built> --old <player's> --out <pack>
The old folder is only read. Rules: update_pack_rules.py. Docs: docs/archipelia/update-pack.md"""
import argparse
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)   # (python -I leaves the script's folder off)
import update_pack_scan as scan  # noqa: E402

PS_DIR = os.path.join(HERE, "update_pack_ps")
SCRIPTS = ["Apply update.cmd", "Apply update.ps1", "Go back to previous version.cmd", "go-back.ps1", "update-common.ps1"]


def size_text(n):
    return "%.1f MB" % (n / 1048576.0) if n < 1 << 30 else "%.2f GB" % (n / float(1 << 30))


def write_manifest(out, changed, added, gone):
    lines = ["# changed: in both folders, different bytes (the old one is backed up, then replaced)",
             "# added: only in the new build", "# gone: only in the old folder; listed, never deleted"]
    lines += ["changed\t" + r for r in changed] + ["added\t" + r for r in added] + ["gone\t" + r for r in gone]
    with open(os.path.join(out, "manifest.txt"), "w", encoding="utf-8", newline="\r\n") as f:
        f.write("\n".join(lines) + "\n")


def copy_scripts(out):
    for name in SCRIPTS:   # (CRLF: cmd labels need it)
        with open(os.path.join(PS_DIR, name), "rb") as f:
            text = f.read().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        with open(os.path.join(out, name), "wb") as f:
            f.write(text)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--new", required=True, help="the built game folder")
    ap.add_argument("--old", required=True, help="a player's current folder (read only)")
    ap.add_argument("--out", required=True, help="the pack folder to make (must be absent or empty)")
    a = ap.parse_args(argv)
    for label, p in (("--new", a.new), ("--old", a.old)):
        if not os.path.isfile(os.path.join(p, "Triforce.exe")):
            sys.exit("%s %s has no Triforce.exe" % (label, p))
    if os.path.exists(a.out) and (not os.path.isdir(a.out) or os.listdir(a.out)):
        sys.exit("--out %s exists and is not empty: not touched" % a.out)
    changed, added, gone = scan.compare(a.new, a.old)
    _, unknown = scan.walk(a.new)
    for name, n in sorted(scan.group_unclassified(unknown).items()):
        print("unclassified: %s%s (not shipped)" % (name, " (%d files)" % n if n > 1 else ""))
    os.makedirs(os.path.join(a.out, "files"), exist_ok=True)
    total = 0
    for rel in changed + added:
        dst = os.path.join(a.out, "files", *rel.split("/"))
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy2(os.path.join(a.new, *rel.split("/")), dst)
        total += os.path.getsize(dst)
    write_manifest(a.out, changed, added, gone)
    copy_scripts(a.out)
    print("changed: %d, added: %d, gone from new (left alone): %d, size to ship: %s"
          % (len(changed), len(added), len(gone), size_text(total)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
