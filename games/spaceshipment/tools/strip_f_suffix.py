#!/usr/bin/env python3
# One-shot fixer (not a reusable tool): strips this dialect's rejected `f`/`F`
# float-literal suffix from every .c/.h file in this port (VIRCON32_C_DIALECT.md
# confirms `float x = 2.5f;` fails outright - "bad floating point literal",
# first documented from games/retrotime's port). Careful to only touch REAL
# float literals (a digit sequence, optionally with a decimal point,
# immediately followed by f/F with no letter/digit/underscore on either
# side) - NOT identifiers that happen to end in a digit+F, like `Vec2F`.
import glob
import os
import re

BASE = os.path.join(os.path.dirname(__file__), "..")

PATTERN = re.compile(r"(?<![A-Za-z_])(\d+\.\d*|\.\d+|\d+)[fF](?![A-Za-z0-9_])")


def fix_file(path):
    text = open(path, "r", encoding="utf-8").read()
    new_text, n = PATTERN.subn(lambda m: m.group(1), text)
    if n > 0:
        open(path, "w", encoding="utf-8").write(new_text)
        print(f"{path}: {n} literal(s) fixed")


def main():
    for pattern in ("main.c", "src/**/*.c", "src/**/*.h"):
        for f in glob.glob(os.path.join(BASE, pattern), recursive=True):
            if os.path.basename(f) == "pd_api.h":
                continue
            fix_file(f)


if __name__ == "__main__":
    main()
