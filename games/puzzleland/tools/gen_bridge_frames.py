#!/usr/bin/env python3
# games/puzzleland/tools/gen_bridge_frames.py
# --------------------------------------------------------------------------
# NOT part of upstream puzzleland_playdate. Upstream's nextstage.c grows a
# "bridge being drawn" reveal animation by calling DrawBitmapSrcRec() with a
# progressively wider srcW (0, 5, 10, ... up to the bridge's full 113px
# width, 24 distinct steps total - see this script's own simulation of the
# exact loop in the port's README) - a runtime crop that this shim's
# drawBitmap() cannot do for a ROM-texture bitmap (see CLAUDE.md's
# DrawBitmapSrcRec limitation, first hit porting games/rubido's peg sprites).
#
# Unlike the player/fairy sprite-strip cases (discrete, pre-existing
# animation frames -> a straightforward LCDBitmapTable), this is a
# CONTINUOUS partial reveal of one static image with no frame data of its
# own. Solved the same way in spirit (precompute at build time instead of
# cropping at runtime) but by SYNTHESIZING the 24 needed frames: each frame
# is the full 113x16 canvas, with columns >= that frame's reveal width made
# fully transparent. Laid out as a 6x4 grid (not a 24-wide strip - a strip
# would be 2712px wide, over this GPU's 1024px max texture dimension) so
# `pd_impl_gfx_registerBitmapTable()`'s columns/rows form can address them.
import os
from PIL import Image

SRC = os.path.join(os.path.dirname(__file__), "..", "assets", "graphics", "bridge.png")
OUT = os.path.join(os.path.dirname(__file__), "..", "assets", "graphics", "bridge-frames.png")

COLS, ROWS = 6, 4  # 24 frames total


def main():
    src = Image.open(SRC).convert("RGBA")
    w, h = src.size  # 113 x 16

    # simulate the exact upstream loop to get the exact reveal-width sequence
    widths = []
    bdw = 0
    while True:
        widths.append(bdw)
        bdw += 5
        if bdw >= w:
            widths.append(w)
            break
    assert len(widths) == COLS * ROWS, f"expected {COLS*ROWS} frames, got {len(widths)}"

    out = Image.new("RGBA", (COLS * w, ROWS * h), (0, 0, 0, 0))
    for i, reveal_w in enumerate(widths):
        col = i % COLS
        row = i // COLS
        frame = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        if reveal_w > 0:
            strip = src.crop((0, 0, reveal_w, h))
            frame.paste(strip, (0, 0))
        out.paste(frame, (col * w, row * h))

    out.save(OUT)
    print(f"wrote {OUT}: {COLS}x{ROWS} grid, cell {w}x{h}, widths={widths}")


if __name__ == "__main__":
    main()
