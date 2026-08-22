#!/usr/bin/env python3
# games/sokoban/tools/gen_levelpacks.py
# --------------------------------------------------------------------------
# NOT part of the original sokoban_playdate source. Converts each of the 18
# real, unmodified upstream .sok level-pack files (bundled by the real game,
# Source/levelpacks/*.sok) into the raw int32-per-character binary format
# this dialect's `embedded int[N] Name = "path";` directive requires (a
# global array read from a file AT COMPILE TIME, stored in ROM - zero RAM,
# per VIRCON32_C_DIALECT.md section 16.4/section 3) - one little-endian
# 4-byte word per source character, with one trailing zero word (the parser,
# CLevelPackFile_parseText, is NUL-terminated-string style: `while(*pchar)`).
#
# Adapted directly from the exact same real, already-shipped, already-
# working technique in C:\github\sokoban_vircon32\assets\convert_file.py (a
# native (non-Playdate) Vircon32 Sokoban port solving the identical embed
# problem) - confirmed correct by that project's own real ROM.
#
# Run once, from this directory, whenever a level pack changes (it won't -
# these are bundled unmodified from upstream). Output goes to
# ../assets/levelpacks/*.bin, referenced by ../src/leveldata.h's `embedded`
# declarations.
# --------------------------------------------------------------------------
import os
import struct

SRC_DIR = r"C:\github\sokoban_playdate\Source\levelpacks"
OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "assets", "levelpacks")

FILES = [
    "696.sok", "Cosmonotes.sok", "Cosmopoly.sok", "Erim Sever Collection.sok",
    "GRIGoRusha 2001.sok", "GRIGoRusha 2002.sok", "GRIGoRusha Remodel Club.sok",
    "GRIGoRusha Special.sok", "GRIGoRusha Star.sok", "GRIGoRusha Sun.sok",
    "LOMA.sok", "Microcosmos.sok", "Minicosmos.sok", "Myriocosmos.sok",
    "Nabokosmos.sok", "Picokosmos.sok", "SokEvo.sok", "SokHard.sok", "SokWhole.sok",
]


def safe_ident(name):
    base = os.path.splitext(name)[0]
    ident = "".join(ch if ch.isalnum() else "_" for ch in base)
    if ident[0].isdigit():
        ident = "Pack_" + ident
    return ident


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    for fn in FILES:
        data = open(os.path.join(SRC_DIR, fn), "rb").read()
        outname = safe_ident(fn) + ".bin"
        outpath = os.path.join(OUT_DIR, outname)
        with open(outpath, "wb") as out:
            for b in data:
                out.write(struct.pack("<i", b))
            out.write(struct.pack("<i", 0))  # NUL terminator word
        print(fn, "->", outname, "elements:", len(data) + 1)


if __name__ == "__main__":
    main()
