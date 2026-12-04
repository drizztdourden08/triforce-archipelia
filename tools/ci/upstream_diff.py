"""Kaeporalia's gate for the game-free regression workflow (docs/archipelia/regression-ci.md): fail only on what fails on
our tree and passes on the Triforce Project's tree at the merge-base. Both lists are printed, nothing is hidden.

    python -I -B tools/ci/upstream_diff.py tests OURS.log UPSTREAM.log [RERUN.log]   # tests/run_all.py outputs
    python -I -B tools/ci/upstream_diff.py gating OURS.log UPSTREAM.log          # fail on ours, pass (or absent) upstream
    python -I -B tools/ci/upstream_diff.py failed OURS.log                          # the checks that failed there, one per line
    python -I -B tools/ci/upstream_diff.py steps NAME --ours O... --upstream U...   # step outcomes of a C++ fixture job

A check that exists only on our tree counts as ours: it fails the gate when it fails. RERUN.log (D-49) is the gating checks
run once more on our tree: one that passes there is flaky (failed once, passed on re-run), listed, not gating; one that
fails again, or is missing from RERUN.log, gates. Exit 1 on a gate failure."""
import argparse
import os
import re
import sys

LINE = re.compile(r"^(pass|FAIL|TIMEOUT)\s+[\d.]+s\s+(\S.*?)\s*$")


def results(path):
    """check name -> status, from the per-check lines tests/run_all.py prints as each check finishes"""
    found = {}
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = LINE.match(line.rstrip("\n"))
            if m:
                found[m.group(2)] = m.group(1)
    return found


def show(title, names):
    return ["%s (%d)" % (title, len(names))] + ["  " + n for n in sorted(names)]


def to_summary(lines):
    """the gate's block on the run's page too: a step shows at most 10 error annotations, and run_all.py's take them all"""
    path = os.environ.get("GITHUB_STEP_SUMMARY")
    if path:
        with open(path, "a", encoding="utf-8") as f:
            f.write("```\n%s\n```\n\n" % "\n".join(lines))


def gating_names(ours, upstream):
    return {n for n, s in ours.items() if s != "pass" and upstream.get(n, "pass") == "pass"}


def compare_tests(ours_log, upstream_log, rerun_log=None):
    ours, upstream = results(ours_log), results(upstream_log)
    rerun = results(rerun_log) if rerun_log else {}
    if not ours:
        lines = ["upstream_diff: no check result in %s: the runner did not finish on our tree" % ours_log, "gate: FAILS, exit 1"]
        print("\n".join(lines), flush=True)
        to_summary(lines)
        return 1
    if not upstream:
        print("upstream_diff: no check result in %s: upstream's run did not finish, so nothing is excused" % upstream_log)
    ours_failed = {n for n, s in ours.items() if s != "pass"}
    both = {n for n in ours_failed if upstream.get(n, "pass") != "pass"}
    first = gating_names(ours, upstream)
    flaky = {n for n in first if rerun.get(n) == "pass"}
    gate = first - flaky
    only_upstream = {n for n, s in upstream.items() if s != "pass" and ours.get(n) == "pass"}
    lines = ["==== Kaeporalia gate: ours %d checks (%d fail), upstream merge-base %d checks (%d fail)" % (
        len(ours), len(ours_failed), len(upstream), sum(s != "pass" for s in upstream.values()))]
    lines += show("fail on ours AND on upstream's tree: upstream's own, listed, not gating", both)
    lines += show("fail on upstream's tree only: ours fixed them", only_upstream)
    lines += show("flaky (failed once, passed on re-run), not gating", flaky)
    lines += show("FAIL ON OURS (again on re-run), PASS ON UPSTREAM (or absent there): the gate", gate)
    lines.append("gate: %s" % ("FAILS, exit 1" if gate else "passes, exit 0"))
    print("\n" + "\n".join(lines), flush=True)
    to_summary(lines)
    return 1 if gate else 0


def compare_steps(name, ours, upstream):
    ours_failed, upstream_failed = "failure" in ours, "failure" in upstream
    print("\n==== Kaeporalia gate, %s: ours %s, upstream merge-base %s" % (
        name, "FAILS" if ours_failed else "passes", "fails" if upstream_failed else "passes"))
    if ours_failed and upstream_failed:
        print("  fails on upstream's tree too: upstream's own, listed, not gating")
    return 1 if ours_failed and not upstream_failed else 0


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="mode", required=True)
    t = sub.add_parser("tests")
    t.add_argument("ours")
    t.add_argument("upstream")
    t.add_argument("rerun", nargs="?")
    g = sub.add_parser("gating")
    g.add_argument("ours")
    g.add_argument("upstream")
    f = sub.add_parser("failed")
    f.add_argument("log")
    s = sub.add_parser("steps")
    s.add_argument("name")
    s.add_argument("--ours", nargs="+", required=True)
    s.add_argument("--upstream", nargs="+", required=True)
    a = p.parse_args()
    if a.mode == "failed":
        print("\n".join(sorted(n for n, st in results(a.log).items() if st != "pass")))
        return 0
    if a.mode == "gating":
        print("\n".join(sorted(gating_names(results(a.ours), results(a.upstream)))))
        return 0
    if a.mode == "tests":
        return compare_tests(a.ours, a.upstream, a.rerun)
    return compare_steps(a.name, a.ours, a.upstream)


if __name__ == "__main__":
    sys.exit(main())
