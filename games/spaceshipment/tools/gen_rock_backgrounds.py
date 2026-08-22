#!/usr/bin/env python3
# games/spaceshipment/tools/gen_rock_backgrounds.py
# --------------------------------------------------------------------------
# NOT part of the original Spaceshipment source. 19 of the 50 real upstream
# levels ship a `.rok` sidecar file (Source/levels/*.rok) - a tiny polygon
# list ("rock mask") that the real game rasterizes AT RUNTIME
# (level_loader.c's trySetRockBackground()) via
# pushContext(rockMask) + fillPolygon() for each rock shape, then composites
# `images/background/rocks.png` through that mask onto a background that's
# either solid black (hides the starfield) or fully transparent (lets the
# starfield show through), depending on a leading flag in the .rok file.
#
# That composition can't run on this shim: pushContext's software target
# only supports clear/setPixel/fillRect/drawRect/fillTriangle/fillEllipse
# for real (shim/pd_impl_context.h) - fillPolygon while pushed is a
# documented SAFE NO-OP (drawing a runtime rock mask this way would silently
# produce an all-black or all-transparent "mask", not a missing rock shape -
# a real correctness hazard, not just a missing visual). Since the whole
# composition is fully deterministic (fixed polygon vertices, fixed source
# image, fixed hideStars flag), this script does the IDENTICAL composition
# ONE TIME at build time with PIL instead, producing one final flattened
# background PNG per `.rok` level - baked and registered exactly like the
# other 4 levels that ship a plain `.png` sidecar background (no runtime
# masking system needed at all).
#
# `.rok` format (plain whitespace/newline-separated integers, no comments):
#   hideStars (0/1)
#   rockCount
#   for each rock: vertexCount, then vertexCount*2 ints (x0,y0,x1,y1,...)
#
# Composition semantics (matching level_loader.c exactly):
#   - base layer: solid opaque black if hideStars, else fully transparent
#   - each rock polygon's interior is replaced with rocks.png's own pixels
#     at that same (x,y) - rocks.png is always the same fixed 400x240 image,
#     drawn at (0,0) unflipped, so no scaling/positioning math is needed.
#
# Usage: python gen_rock_backgrounds.py
# Writes ..\assets\images\levelbg\rok_<NN>.png for each .rok file, one per
# level index (0-based, matching gen_levels.py's own level ordering).
import glob
import os

from PIL import Image, ImageDraw

SRC_DIR = r"C:\github\Spaceshipment\Source\levels"
ROCKS_PNG = r"C:\github\Spaceshipment\Source\images\background\rocks.png"
OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "assets", "images", "levelbg")

W, H = 400, 240


def parse_rok(path):
    nums = [int(x) for x in open(path, "r", encoding="utf-8", errors="replace").read().split()]
    idx = [0]

    def nxt():
        v = nums[idx[0]]
        idx[0] += 1
        return v

    hide_stars = nxt() != 0
    rock_count = nxt()
    rocks = []
    for _ in range(rock_count):
        vcount = nxt()
        pts = [(nxt(), nxt()) for _ in range(vcount)]
        rocks.append(pts)
    return hide_stars, rocks


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    rocks_img = Image.open(ROCKS_PNG).convert("RGBA")
    assert rocks_img.size == (W, H), rocks_img.size

    all_obl = sorted(glob.glob(os.path.join(SRC_DIR, "*.obl")))
    count = 0
    for i, obl in enumerate(all_obl):
        rok_path = os.path.splitext(obl)[0] + ".rok"
        if not os.path.exists(rok_path):
            continue

        hide_stars, rocks = parse_rok(rok_path)

        mask = Image.new("L", (W, H), 0)
        draw = ImageDraw.Draw(mask)
        for pts in rocks:
            draw.polygon(pts, fill=255)

        base_color = (0, 0, 0, 255) if hide_stars else (0, 0, 0, 0)
        out_img = Image.new("RGBA", (W, H), base_color)
        out_img.paste(rocks_img, (0, 0), mask)

        out_path = os.path.join(OUT_DIR, "rok_%02d.png" % i)
        out_img.save(out_path)
        count += 1
        print("level %2d (%s) -> %s (hideStars=%s, %d rocks)" %
              (i, os.path.basename(rok_path), os.path.basename(out_path), hide_stars, len(rocks)))

    print("Wrote %d composited rock backgrounds." % count)


if __name__ == "__main__":
    main()
