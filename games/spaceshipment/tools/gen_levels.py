#!/usr/bin/env python3
# games/spaceshipment/tools/gen_levels.py
# --------------------------------------------------------------------------
# NOT part of the original Spaceshipment source. Spaceshipment's 50 real,
# unmodified upstream `.obl` level files (Source/levels/*.obl - a simple
# human-readable TEXT format: whitespace-separated numbers in a fixed
# per-level-type order, `#` starts a comment to end-of-line) are loaded at
# RUNTIME on real hardware via pd->file->open()/read() - this shim has no
# filesystem at all for bundled read-only assets (CLAUDE.md point 3), so
# every level must be baked into the ROM at BUILD time instead, using this
# dialect's `embedded int[N] = "path.bin";` directive (one 4-byte word per
# array element, VIRCON32_C_DIALECT.md section 3/16.4) - the same technique
# established by games/sokoban's tools/gen_levelpacks.py and
# games/puzzleland's reused sibling binary, but built fresh here since no
# native (non-Playdate) Vircon32 sibling port of Spaceshipment exists to
# borrow an already-solved format from.
#
# Unlike sokoban's variable-length NUL-terminated text blob, this game's
# level data is fully STRUCTURED (player pos / target / planet list / wall
# list), so this script parses each .obl into real fields rather than
# embedding raw text, and emits ONE fixed-size binary "level pack" (all 50
# levels concatenated, one fixed-size record per level) plus a matching C
# header (src/level_data.h) with the `embedded` declaration, per-level
# planet/wall COUNTS (needed since every level's actual planet/wall count is
# far below the padded maximum - see below), and a level NAME table (plain
# string literals, since there are only 50 short names - no need to embed
# these as binary).
#
# Record layout (all ints, one word each) - MAX_PLANETS=59, MAX_WALLS=336
# are the real maximums across all 50 levels (found by scanning every file):
#   selectX, selectY                     - final level-select-screen node
#                                           position (see below for how this
#                                           is computed to match the real
#                                           game's own cumulative-offset
#                                           algorithm, ported from
#                                           level_select/levels.c's
#                                           processFile())
#   playerX, playerY
#   targetSize, targetX, targetY
#   planetCount
#   planets[MAX_PLANETS] * (mass, x, y)  - padded with zeros past planetCount
#   wallCount
#   walls[MAX_WALLS] * (x1, y1, x2, y2)  - padded with zeros past wallCount
#
# Total words per level = 2+2+3+1+59*3+1+336*4 = 1528. 50 levels -> 76400
# words (~305KB) - trivial for ROM (embedded data costs zero RAM, read
# directly from ROM address space).
#
# Also handles the `.rok`/`.png` level-background sidecar files: see
# gen_rock_backgrounds.py for the `.rok` (rock-mask) case; a level with a
# `.png` sidecar just gets that PNG copied+registered directly (no
# processing needed - it's already a plain background image with no mask).
# This script only emits which levels HAVE a background and its registered
# path key, matching the two other scripts' own output naming.
#
# Usage: python gen_levels.py
# Reads from C:\github\Spaceshipment\Source\levels\*.obl
# Writes ..\assets\levels\levels.bin and ..\src\level_data.h
import glob
import os
import struct

SRC_DIR = r"C:\github\Spaceshipment\Source\levels"
OUT_BIN_DIR = os.path.join(os.path.dirname(__file__), "..", "assets", "levels")
OUT_HEADER = os.path.join(os.path.dirname(__file__), "..", "src", "level_data.h")

MAX_PLANETS = 59
MAX_WALLS = 336


def parse_obl(path):
    text = open(path, "r", encoding="utf-8", errors="replace").read()
    nums = []
    for line in text.splitlines():
        line = line.split("#")[0].strip()
        if line:
            nums.extend(int(x) for x in line.split())
    idx = [0]

    def nxt():
        v = nums[idx[0]]
        idx[0] += 1
        return v

    offx, offy = nxt(), nxt()
    px, py = nxt(), nxt()
    tsize, tx, ty = nxt(), nxt(), nxt()
    nplan = nxt()
    planets = [(nxt(), nxt(), nxt()) for _ in range(nplan)]
    nwall = nxt()
    walls = [(nxt(), nxt(), nxt(), nxt()) for _ in range(nwall)]
    return {
        "offx": offx, "offy": offy,
        "px": px, "py": py,
        "tsize": tsize, "tx": tx, "ty": ty,
        "planets": planets, "walls": walls,
    }


def safe_name(fn):
    # "01-Level 1.obl" -> "Level 1"; "03-Giant.obl" -> "Giant"
    base = os.path.splitext(os.path.basename(fn))[0]
    # drop the leading "NN-" prefix
    dash = base.find("-")
    return base[dash + 1:] if dash >= 0 else base


def c_string_literal(s):
    out = []
    for ch in s:
        if ch == '"' or ch == "\\":
            out.append("\\" + ch)
        else:
            out.append(ch)
    return '"' + "".join(out) + '"'


def main():
    os.makedirs(OUT_BIN_DIR, exist_ok=True)
    files = sorted(glob.glob(os.path.join(SRC_DIR, "*.obl")))
    levels = [parse_obl(f) for f in files]
    names = [safe_name(f) for f in files]

    # Replicate level_select/levels.c's processFile() cumulative-offset
    # algorithm EXACTLY (including its "landed on the exact same spot as
    # the previous node" collision nudge) to get each level-select node's
    # final screen position, since that logic originally ran at runtime
    # against pd->file->listfiles() results in FILENAME-SORTED order -
    # this script processes the same files in the same sorted order.
    select_positions = []
    prevx, prevy = 0, 0
    for i, lvl in enumerate(levels):
        x = prevx + lvl["offx"]
        y = prevy + lvl["offy"]
        if x == prevx and y == prevy and i != 0:
            x += 150
            y += 50
        prevx, prevy = x, y
        select_positions.append((x, y))

    # Which levels have a background sidecar (.png direct or .rok mask)?
    has_png_bg = set()
    has_rok_bg = set()
    for i, f in enumerate(files):
        stem = os.path.splitext(f)[0]
        if os.path.exists(stem + ".png"):
            has_png_bg.add(i)
        elif os.path.exists(stem + ".rok"):
            has_rok_bg.add(i)

    for i in sorted(set(range(len(levels))) - has_png_bg - has_rok_bg):
        pass  # no background - fine, matches upstream (backgroundImage stays NULL)

    max_planets_found = max(len(l["planets"]) for l in levels)
    max_walls_found = max(len(l["walls"]) for l in levels)
    if max_planets_found > MAX_PLANETS or max_walls_found > MAX_WALLS:
        raise SystemExit(f"MAX_PLANETS/MAX_WALLS too small! found {max_planets_found}/{max_walls_found}")

    record_words = 2 + 2 + 3 + 1 + MAX_PLANETS * 3 + 1 + MAX_WALLS * 4

    with open(os.path.join(OUT_BIN_DIR, "levels.bin"), "wb") as out:
        for i, lvl in enumerate(levels):
            words = []
            words += list(select_positions[i])
            words += [lvl["px"], lvl["py"]]
            words += [lvl["tsize"], lvl["tx"], lvl["ty"]]
            words.append(len(lvl["planets"]))
            for j in range(MAX_PLANETS):
                if j < len(lvl["planets"]):
                    words += list(lvl["planets"][j])
                else:
                    words += [0, 0, 0]
            words.append(len(lvl["walls"]))
            for j in range(MAX_WALLS):
                if j < len(lvl["walls"]):
                    words += list(lvl["walls"][j])
                else:
                    words += [0, 0, 0, 0]
            assert len(words) == record_words, (len(words), record_words)
            for w in words:
                out.write(struct.pack("<i", w))

    total_words = record_words * len(levels)

    with open(OUT_HEADER, "w", encoding="utf-8") as h:
        h.write("// GENERATED by tools/gen_levels.py - do not edit by hand.\n")
        h.write("// One embedded binary blob (see this script's own header comment for the\n")
        h.write("// exact record layout) holding all %d real, unmodified upstream levels.\n" % len(levels))
        h.write("#ifndef SPACESHIPMENT_LEVEL_DATA_H\n#define SPACESHIPMENT_LEVEL_DATA_H\n\n")
        h.write("#define LEVEL_COUNT %d\n" % len(levels))
        h.write("#define LEVEL_MAX_PLANETS %d\n" % MAX_PLANETS)
        h.write("#define LEVEL_MAX_WALLS %d\n" % MAX_WALLS)
        h.write("#define LEVEL_RECORD_WORDS %d\n\n" % record_words)
        h.write("embedded int[%d] kLevelData = \"assets\\\\levels\\\\levels.bin\";\n\n" % total_words)
        h.write("int*[%d] kLevelNames = {\n" % len(levels))
        for n in names:
            h.write("    %s,\n" % c_string_literal(n))
        h.write("};\n\n")
        h.write("// 1 = level has a background image registered under key \"levels/bg/<index>\"\n")
        h.write("int[%d] kLevelHasBackground = {\n    " % len(levels))
        for i in range(len(levels)):
            has_bg = 1 if (i in has_png_bg or i in has_rok_bg) else 0
            h.write("%d, " % has_bg)
        h.write("\n};\n\n")
        h.write("#endif\n")

    print("Wrote %d levels, %d words total (%d bytes) -> assets/levels/levels.bin" %
          (len(levels), total_words, total_words * 4))
    print("Levels with backgrounds:", sorted(has_png_bg | has_rok_bg))
    print("(.png direct: %d, .rok mask: %d)" % (len(has_png_bg), len(has_rok_bg)))


if __name__ == "__main__":
    main()
