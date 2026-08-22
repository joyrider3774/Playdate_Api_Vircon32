#!/usr/bin/env python3
# games/spaceshipment/tools/repack_planets.py
# --------------------------------------------------------------------------
# NOT part of the original Spaceshipment source. Spaceshipment ships 8
# planet "mass tier" animation tables (Source/images/planets/*-table-W-H.png,
# each a 10-column x 5-row grid of 50 rotation-animation frames, one tier per
# planet mass value 180/300/400/600/900/1200/1800/4800) - upstream loads
# whichever tier's texture is closest to a given level's actual planet mass
# and (for masses that don't exactly match a tier) scales it at DRAW time via
# drawScaledBitmap, so most planets in this game are already drawn "scaled
# from a nearby reference texture", not at native pixel size (confirmed by
# scanning every level's actual planet masses - only 3 of ~250 total planet
# instances across all 50 levels use a mass that exactly matches a tier).
#
# Four of the eight tables already fit under Vircon32's 1024x1024 max GPU
# texture dimension at full native resolution (180/300/400/600 - the
# largest of these, 600-table-100-100.png, is 1000x500). The other four
# badly exceed it: 900 (1500x750), 1200 (2000x1000), 1800 (3000x1500), and
# especially 4800 (8000x4000 - 32 million total pixels, ~30x the ~1 million
# pixel budget of one 1024x1024 texture). A grid RESHAPE alone (the
# technique games/retrotime's repack_spritesheets.py established for
# tall/thin tables whose total pixel AREA already fits some squarer shape)
# cannot fix these - the total pixel area itself is too large at ANY grid
# shape, so a real resolution DOWNSCALE is required (the same conclusion
# games/retrotime reached for 3 of its own sprite sheets).
#
# Packing math actually used: laying out 50 frames as a squarer 8-column x
# 7-row grid (56 slots, 6 unused - same "table has a few more cells than
# frames actually used" pattern shim/pd_impl_bitmap.h's own
# registerBitmapTable comment already documents as normal) instead of the
# source's native 10x5 gives a LARGER safe per-cell cap than the naive
# 10-wide layout would: max cell size = min(1024/8, 1024/7) = min(128, 146)
# = 128px - notably better than the ~102px a 10-column layout would force
# (10*102=1024). So the rule applied uniformly to all 8 tables is:
#     bakedCell = min(nativeCell, 128)
# which leaves the 4 already-small tables COMPLETELY UNTOUCHED at native
# resolution (180:30px, 300:50px, 400:67px, 600:100px, all already <128)
# and downscales the 4 oversized ones to a real, uniform 128px cell
# (900: 150->128, a mild ~15% reduction; 1200: 200->128; 1800: 300->128;
# 4800: 800->128, the most severe, a ~6.25x linear reduction - unavoidable
# given the hardware's fixed 1024x1024 ceiling, see the README for how this
# looks in practice and why a per-tier multi-texture split wasn't pursued).
#
# Since the baked cell size no longer matches upstream's own implied
# "native pixel = mass/12 radius" assumption for the 4 downscaled tiers,
# src/level/draw_planets.c does NOT replicate upstream's split
# exact-match-draws-unscaled / no-match-scales-to-nearest logic verbatim -
# it uses drawScaledBitmap UNCONDITIONALLY for every planet, computing
# scale = (mass/12 actual radius) / (bakedCell/2), which is scale=1.0 (a
# genuine no-op multiply) for the 4 untouched tiers and correctly upscales
# from the smaller baked source for the 4 downscaled ones - this keeps
# on-screen planet SIZE always correct (matches upstream's own physics-
# derived radius exactly), only texture DETAIL is reduced for the 4 giant
# tiers, never position/size.
#
# Usage: python repack_planets.py
# Reads C:\github\Spaceshipment\Source\images\planets\*-table-*.png
# Writes ..\assets\images\planets\planet_<mass>.png (8 files) and
# ..\src\planet_data.h (kPlanetSizes/kPlanetBakedCell arrays).
import glob
import os
import re

from PIL import Image

SRC_DIR = r"C:\github\Spaceshipment\Source\images\planets"
OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "assets", "images", "planets")
OUT_HEADER = os.path.join(os.path.dirname(__file__), "..", "src", "planet_data.h")

FRAMES = 50
NATIVE_COLS, NATIVE_ROWS = 10, 5
NEW_COLS, NEW_ROWS = 8, 7
MAX_CELL = 128


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    files = sorted(glob.glob(os.path.join(SRC_DIR, "*-table-*.png")),
                    key=lambda p: int(re.match(r"(\d+)-table", os.path.basename(p)).group(1)))

    sizes = []
    baked_cells = []

    for f in files:
        base = os.path.basename(f)
        m = re.match(r"(\d+)-table-(\d+)-(\d+)\.png", base, re.IGNORECASE)
        mass, cw, ch = int(m.group(1)), int(m.group(2)), int(m.group(3))
        assert cw == ch, "expected square cells"

        src = Image.open(f).convert("RGBA")
        assert src.size == (cw * NATIVE_COLS, ch * NATIVE_ROWS), (f, src.size, cw, ch)

        baked_cell = min(cw, MAX_CELL)
        out_img = Image.new("RGBA", (baked_cell * NEW_COLS, baked_cell * NEW_ROWS), (0, 0, 0, 0))

        for i in range(FRAMES):
            sc, sr = i % NATIVE_COLS, i // NATIVE_COLS
            box = (sc * cw, sr * ch, sc * cw + cw, sr * ch + ch)
            frame = src.crop(box)
            if baked_cell != cw:
                frame = frame.resize((baked_cell, baked_cell), Image.LANCZOS)

            dc, dr = i % NEW_COLS, i // NEW_COLS
            out_img.paste(frame, (dc * baked_cell, dr * baked_cell))

        out_path = os.path.join(OUT_DIR, "planet_%d.png" % mass)
        out_img.save(out_path)
        sizes.append(mass)
        baked_cells.append(baked_cell)
        print("mass %5d: native cell %3d -> baked cell %3d, table %dx%d" %
              (mass, cw, baked_cell, out_img.width, out_img.height))

    with open(OUT_HEADER, "w", encoding="utf-8") as h:
        h.write("// GENERATED by tools/repack_planets.py - do not edit by hand.\n")
        h.write("#ifndef SPACESHIPMENT_PLANET_DATA_H\n#define SPACESHIPMENT_PLANET_DATA_H\n\n")
        h.write("#define PLANET_TABLES_LEN %d\n" % len(sizes))
        h.write("#define PLANET_TABLE_COLS %d\n" % NEW_COLS)
        h.write("#define PLANET_TABLE_ROWS %d\n" % NEW_ROWS)
        h.write("#define PLANET_TABLE_FRAMES %d\n\n" % FRAMES)
        h.write("int[%d] kPlanetSizes = {%s};\n" % (len(sizes), ", ".join(str(s) for s in sizes)))
        h.write("int[%d] kPlanetBakedCell = {%s};\n\n" % (len(baked_cells), ", ".join(str(c) for c in baked_cells)))
        h.write("#endif\n")

    print("Wrote planet_data.h")


if __name__ == "__main__":
    main()
