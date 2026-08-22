#!/usr/bin/env python3
# examples/demo3/tools/reorder_font.py
# --------------------------------------------------------------------------
# Copied verbatim from games/puzzleland/tools/reorder_font.py (that copy's
# own header comment, describing the ORIGINAL Mini Sans problem it was
# written for, is kept below unmodified) - included here as a real,
# runnable part of this example so "how do I bake a font whose source
# glyph table isn't already in ASCII order" has a complete, working answer
# in one place, not just a game-specific one-off. demo3's own Nano Sans
# font (games/blockdude/assets/fonts/Nano Sans/) hits the identical
# problem this script solves - see examples/demo3/Make.bat for how it's
# actually invoked as part of that build, and font_data.h for the widths
# array it produces.
#
# Original header, for the problem this script was FIRST written to solve:
# --------------------------------------------------------------------------
# NOT part of upstream puzzleland_playdate. This game's "Mini Sans"/"Mini Sans
# 2X" bundled fonts (Source/fonts/Mini Sans*/*.fnt + *-table-*.png) are real
# Playdate glyph tables, but - unlike Asheville-Sans-14-Bold (already
# contiguous ASCII 32..126 order, portable with the existing
# tools/fnt_to_widths.py + a plain png2vircon bake, same as games/rubido) -
# their .fnt files list glyphs in a CUSTOM, non-alphabetical order (space,
# ., A, B, T, a, b, c, ... then a block of digits/uppercase, then symbols,
# then a handful of non-ASCII decorative glyphs at the end: yen sign,
# ellipsis, trademark, etc). shim/pd_impl_text.h's pd_impl_gfx_registerFont()
# assumes a CONTIGUOUS ASCII range mapped row-major onto the table image -
# it has no concept of a per-glyph remapping table, so the source table
# can't be baked as-is and read correctly.
#
# Rather than extend the shim (a real font system is explicitly documented
# as out of scope beyond the one contiguous-ASCII-range case, and this game
# has just two such fonts), this script REBUILDS a new glyph-table PNG in
# real ASCII order (32 space .. 126 ~) by cropping each source glyph cell
# (found via its position in the .fnt file's own declared order) and
# pasting it into the correct ASCII-ordered destination cell. Any of the
# 95 printable ASCII codepoints missing from the source set (this game's
# fonts cover the full printable set) would be left blank; any source glyph
# beyond ASCII 126 (the handful of decorative unicode extras) is simply
# dropped - confirmed by grep against this game's own source that no text
# anywhere ever needs them.
#
# Usage: reorder_font.py <in.fnt> <in-table.png> <cellW> <cellH> <out.png> [scale]
# Prints the resulting `int[95] kGlyphWidths = {...};` array plus the
# columns/rows of the NEW (ASCII-ordered) table to stdout.
#
# Optional trailing `scale` (default 1, examples/demo3's own addition - the
# original puzzleland version never needed it since Panic ships real 1x/2x
# variants as separate bundled assets, but not every font has a pre-baked
# "2X" table the way Mini Sans does): an integer multiplier applied via
# nearest-neighbor upscaling (Image.NEAREST - preserves crisp pixel-art
# edges, no blur, matching how a real pixel font's own "2X" variant looks)
# to both the output cell size and every printed glyph width, so a font
# with no bundled 2x asset can still get a genuine, correctly-scaled one.
import sys
from PIL import Image

DEST_COLS = 16  # matches the source tables' own column count


def main():
    if len(sys.argv) not in (6, 7):
        print("usage: reorder_font.py <in.fnt> <in-table.png> <cellW> <cellH> <out.png> [scale]")
        return 1

    fnt_path, png_path, cell_w, cell_h, out_path = sys.argv[1:6]
    cell_w = int(cell_w)
    cell_h = int(cell_h)
    scale = int(sys.argv[6]) if len(sys.argv) == 7 else 1

    entries = []  # (codepoint, width) in SOURCE file order
    with open(fnt_path, "r", encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line or line.startswith("tracking="):
                continue
            parts = line.split("\t")
            token = parts[0]
            width = int(parts[-1])
            cp = 32 if token == "space" else ord(token)
            entries.append((cp, width))

    src_img = Image.open(png_path).convert("RGBA")
    src_cols = src_img.width // cell_w

    cp_to_srcidx = {}
    cp_to_width = {}
    for i, (cp, width) in enumerate(entries):
        cp_to_srcidx[cp] = i
        cp_to_width[cp] = width

    dest_rows = (95 + DEST_COLS - 1) // DEST_COLS
    out_img = Image.new("RGBA", (DEST_COLS * cell_w, dest_rows * cell_h), (0, 0, 0, 0))

    widths = []
    fallback_w = cp_to_width.get(32, 4)
    missing = []
    for dest_i, cp in enumerate(range(32, 127)):
        dcol = dest_i % DEST_COLS
        drow = dest_i // DEST_COLS
        if cp in cp_to_srcidx:
            si = cp_to_srcidx[cp]
            scol = si % src_cols
            srow = si // src_cols
            box = (scol * cell_w, srow * cell_h, scol * cell_w + cell_w, srow * cell_h + cell_h)
            glyph = src_img.crop(box)
            out_img.paste(glyph, (dcol * cell_w, drow * cell_h))
            widths.append(cp_to_width[cp])
        else:
            widths.append(fallback_w)
            missing.append(chr(cp))

    out_cell_w, out_cell_h = cell_w, cell_h
    if scale != 1:
        out_cell_w, out_cell_h = cell_w * scale, cell_h * scale
        out_img = out_img.resize((DEST_COLS * out_cell_w, dest_rows * out_cell_h), Image.NEAREST)
        widths = [w * scale for w in widths]

    out_img.save(out_path)

    if missing:
        print(f"// NOTE: {len(missing)} ASCII glyphs missing from source, left blank: {missing}", file=sys.stderr)

    print(f"// generated by tools/reorder_font.py from {fnt_path} (reordered to ASCII 32..126{f', {scale}x scale' if scale != 1 else ''})")
    print(f"// new table: {DEST_COLS} cols x {dest_rows} rows, cell {out_cell_w}x{out_cell_h} -> {out_path}")
    print(f"int[{len(widths)}] kGlyphWidths = {{")
    for i in range(0, len(widths), 16):
        row = widths[i:i + 16]
        print("    " + ", ".join(str(w) for w in row) + ",")
    print("};")
    print(f"// columns={DEST_COLS} rows={dest_rows}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
