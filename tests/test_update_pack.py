"""tools/archipelia/update_pack.py on small fake folders: what is included and left out, the pack's contents, and (on
Windows, with PowerShell) apply then go back giving byte-identical files.

    python -I -B tests/test_update_pack.py
"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools", "archipelia"))
import update_pack  # noqa: E402
import update_pack_rules as rules  # noqa: E402

PS = shutil.which("powershell") if os.name == "nt" else None


def put(root, rel, data):
    p = os.path.join(root, *rel.split("/"))
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p, "wb") as f:
        f.write(data)


def tree(root):
    out = {}
    for base, _, files in os.walk(root):
        for f in files:
            p = os.path.join(base, f)
            with open(p, "rb") as h:
                out[os.path.relpath(p, root)] = h.read()
    return out


class UpdatePackTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix="update pack ")
        self.new, self.old, self.out = (os.path.join(self.tmp, n) for n in ("new", "old", "out"))
        for root, ver in ((self.new, b"2"), (self.old, b"1")):
            put(root, "Triforce.exe", b"exe" + ver)
            put(root, "SDL3.dll", b"same")
            put(root, "prompts/a.bin", b"p" + ver)
            put(root, "prompts/Common.bntx.zs", b"made by the game" + ver)
            put(root, "user/save", b"save" + ver)
            put(root, "settings.ini", b"s" + ver)
            put(root, "archipelia/seats.json", b"seats" + ver)
            put(root, "triforce_log.txt", b"log" + ver)
        put(self.new, "wgpu_native.dll", b"added")
        put(self.new, "archipelia/ootrr.apworld", b"world")
        put(self.new, "mystery.dat", b"?")
        put(self.old, "prompts/old_only.bin", b"gone")

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def test_rules(self):
        self.assertEqual(rules.classify("Triforce.exe")[0], "include")
        self.assertEqual(rules.classify("archipelia/seats.json")[0], "exclude")
        self.assertEqual(rules.classify("archipelia/patches/x.apootrr")[0], "exclude")
        self.assertEqual(rules.classify("user/save")[0], "exclude")
        self.assertIsNone(rules.classify("mystery.dat")[0])

    def test_pack(self):
        self.assertEqual(update_pack.main(["--new", self.new, "--old", self.old, "--out", self.out]), 0)
        shipped = {k.replace(os.sep, "/") for k in tree(os.path.join(self.out, "files"))}
        self.assertEqual(shipped, {"Triforce.exe", "prompts/a.bin", "wgpu_native.dll", "archipelia/ootrr.apworld"})
        manifest = open(os.path.join(self.out, "manifest.txt"), encoding="utf-8").read()
        self.assertIn("gone\tprompts/old_only.bin", manifest)
        self.assertTrue(os.path.isfile(os.path.join(self.out, "Apply update.cmd")))
        with self.assertRaises(SystemExit):   # (not empty now)
            update_pack.main(["--new", self.new, "--old", self.old, "--out", self.out])

    @unittest.skipUnless(PS, "needs Windows PowerShell")
    def test_apply_then_go_back(self):
        update_pack.main(["--new", self.new, "--old", self.old, "--out", self.out])
        before = tree(self.old)
        ps1 = os.path.join(self.out, "Apply update.ps1")
        run = lambda *a: subprocess.run([PS, "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", *a], capture_output=True, text=True)
        self.assertEqual(run(ps1, "-GameFolder", self.old, "-DryRun").returncode, 0)
        self.assertEqual(tree(self.old), before)
        self.assertEqual(run(ps1, "-GameFolder", self.old).returncode, 0)
        self.assertEqual(open(os.path.join(self.old, "Triforce.exe"), "rb").read(), b"exe2")
        self.assertTrue(os.path.isfile(os.path.join(self.old, "Go back to previous version.cmd")))
        self.assertEqual(run(os.path.join(self.old, "_previous", "go-back.ps1")).returncode, 0)
        after = {k: v for k, v in tree(self.old).items() if not k.startswith("_previous") and k != "Go back to previous version.cmd"}
        self.assertEqual(after, before)


if __name__ == "__main__":
    unittest.main()
