#!/usr/bin/env python3
# One-shot fixer (not reusable) - this port's own C/H files were transcribed
# with upstream's bare `#include "some_header.h"` lines, but many of those
# headers actually live in a DIFFERENT subdirectory than the including file
# (e.g. src/level/level.c including src/utils/alerts.h) - since nested
# quoted #includes resolve relative to the INCLUDING file's own directory on
# this platform (not a global search path), every cross-directory include
# needs an explicit relative "../subdir/" prefix. Same-directory includes
# (e.g. src/level_select/level_select.c including its own sibling
# src/level_select/draw.h) are left untouched - they already resolve
# correctly as bare filenames.
import os
import re

BASE = os.path.join(os.path.dirname(__file__), "..", "src")
SUBDIRS = ["utils", "level", "level_select", "end_credits"]

# build: header filename -> subdir it actually lives in (relative to src/)
header_dir = {}
for d in SUBDIRS:
    full = os.path.join(BASE, d)
    for f in os.listdir(full):
        if f.endswith(".h") and f != "pd_api.h":
            header_dir[f] = d

INCLUDE_RE = re.compile(r'#include\s+"([A-Za-z0-9_]+\.h)"')


def fix_file(path, own_subdir):
    text = open(path, "r", encoding="utf-8").read()
    changed = False

    def repl(m):
        nonlocal changed
        hdr = m.group(1)
        if hdr not in header_dir:
            return m.group(0)  # pd_api.h or unknown - leave alone
        target_dir = header_dir[hdr]
        if target_dir == own_subdir:
            return m.group(0)  # same directory, bare filename already correct
        changed = True
        if own_subdir == "":
            return f'#include "{target_dir}/{hdr}"'
        return f'#include "../{target_dir}/{hdr}"'

    new_text = INCLUDE_RE.sub(repl, text)
    if changed:
        open(path, "w", encoding="utf-8").write(new_text)
        print(f"fixed: {path}")


def main():
    # files directly in src/ (game.c, main.c) - "own_subdir" is "" (src root)
    for f in os.listdir(BASE):
        if f.endswith((".c", ".h")) and os.path.isfile(os.path.join(BASE, f)):
            fix_file(os.path.join(BASE, f), "")

    for d in SUBDIRS:
        full = os.path.join(BASE, d)
        for f in os.listdir(full):
            if f.endswith((".c", ".h")) and f != "pd_api.h":
                fix_file(os.path.join(full, f), d)


if __name__ == "__main__":
    main()
