"""Kaeporalia (docs/archipelia/regression-ci.md): copy a test run's output into the step's log with every line cut at
LIMIT characters. GitHub's step log keeps nothing after one very long line: in runs 47336918862 and 47342206215 the log of
"Every test" stopped on both OSes right before tests/test_menu_i18n.py's assertIn message (one line of 85,798 characters,
the menu's whole text set), and neither the gate's block nor the runner's own "Process completed" line was shown after it.
The file tee writes beside this keeps every line whole for the gate.

    ... | python -I -B tools/ci/clip_lines.py        # stdin, line by line as it comes
    python -I -B tools/ci/clip_lines.py FILE          # a file"""
import sys

LIMIT = 4000  # (the longest line those runs showed whole was 12,400 characters)


def clip(raw):
    text = raw.decode("utf-8", "replace").rstrip("\r\n")
    if len(text) > LIMIT:
        text = "%s ... [%d more characters cut from this log by tools/ci/clip_lines.py]" % (text[:LIMIT], len(text) - LIMIT)
    return (text + "\n").encode("utf-8")


def main(argv):
    out = sys.stdout.buffer
    with open(argv[1], "rb") if len(argv) > 1 else sys.stdin.buffer as src:
        for raw in iter(src.readline, b""):
            out.write(clip(raw))
            out.flush()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
