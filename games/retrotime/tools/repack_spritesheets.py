#!/usr/bin/env python3
"""
games/retrotime/tools/repack_spritesheets.py

Re-tiles a handful of real upstream retrotime_playdate sprite-sheet PNGs into
denser grids that fit under Vircon32's 1024x1024 max GPU texture dimension -
see vircon_assets.c's own header comment for why these five specifically
needed it (three genuinely needed a resolution downscale; two just needed a
better-shaped grid at full native resolution). Not run automatically by
Make.bat - the repacked PNGs are committed under assets/graphics/ directly,
this script only documents/reproduces how they were made from the real
upstream Source/graphics/ files if ever needed again.

Usage (from this directory, with the real upstream retrotime_playdate repo
checked out as a sibling of this project):
    python3 repack_spritesheets.py <path-to-retrotime_playdate>/Source/graphics
"""

import sys
import os
import math
from PIL import Image

MAXDIM = 1024


def repack( src_path, src_cols, src_rows, out_path, new_cols, new_rows ):
    im = Image.open( src_path ).convert( "RGBA" )
    w, h = im.size
    cell_w = w // src_cols
    cell_h = h // src_rows
    n = src_cols * src_rows
    frames = []
    for r in range( src_rows ):
        for c in range( src_cols ):
            frames.append( im.crop( (c * cell_w, r * cell_h, (c + 1) * cell_w, (r + 1) * cell_h) ) )

    scale = min( 1.0, MAXDIM / (new_cols * cell_w), MAXDIM / (new_rows * cell_h) )
    new_cell_w = max( 1, int( cell_w * scale ) )
    new_cell_h = max( 1, int( cell_h * scale ) )
    canvas = Image.new( "RGBA", (new_cols * new_cell_w, new_rows * new_cell_h), (0, 0, 0, 0) )
    for i, frame in enumerate( frames ):
        if scale < 1.0:
            frame = frame.resize( (new_cell_w, new_cell_h), Image.LANCZOS )
        cx = (i % new_cols) * new_cell_w
        cy = (i // new_cols) * new_cell_h
        canvas.paste( frame, (cx, cy) )
    canvas.save( out_path )
    print( f"{src_path}: native {src_cols}x{src_rows} cell {cell_w}x{cell_h} -> "
           f"{out_path} grid {new_cols}x{new_rows} cell {new_cell_w}x{new_cell_h} "
           f"canvas {canvas.size} (frames={n}, scale={scale:.3f})" )
    return new_cols, new_rows, new_cell_w, new_cell_h


def repack_watergrass_band( src_path, src_cols, src_rows, out_path, crop_x0, crop_w, new_cols, new_rows ):
    """Real bug fix (see CLAUDE.md / games/retrotime/README.md "Real bug found
    and fixed: Toady's water/road/grass background tiles"): the original
    `repack()` above preserved watergrass.png's NATIVE 448x16 per-cell size,
    which is correct for real Playdate hardware (where `CImage_DrawImageFuzeTex`'s
    `DrawBitmapSrcRec` helper draws that whole 448-wide strip once per row,
    centered on column 0's slot, and relies on a real destination clip rect
    to reveal only the part that overlaps the playfield) but wrong for this
    shim, where `drawBitmap` on a ROM-texture bitmap only does a bounding-box
    REJECT, never real per-pixel clipping - so the same call draws the FULL
    448px width unclipped, bleeding far outside the playfield on one side
    while a naive "just shrink the cell" fix would undershoot on the other
    (see the README for the exact derivation).

    This crops out exactly the DESTINATION-space window real, correct
    clipping would have left visible - `crop_x0`/`crop_w` in NATIVE-cell-local
    pixels - from every one of the sheet's native frames (not just the ones
    the game actually uses, so frame numbering/`tilenr` stays unchanged), and
    repacks them into a new, denser (`new_cols`x`new_rows`) grid at that
    cropped size so the whole sheet still fits under Vircon32's 1024px max
    texture dimension. `frog_watergrass.png`'s specific numbers
    (crop_x0=216, crop_w=224, new grid 3x5) are derived in the README from
    `CGameFrog_playerspeed`/`numcols`/`screenleft` - regenerate via:
        python3 repack_spritesheets.py <retrotime_playdate>/Source/graphics
    if any of those constants ever change.
    """
    im = Image.open( src_path ).convert( "RGBA" )
    w, h = im.size
    cell_w = w // src_cols
    cell_h = h // src_rows
    n = src_cols * src_rows
    canvas = Image.new( "RGBA", (new_cols * crop_w, new_rows * cell_h), (0, 0, 0, 0) )
    for i in range( n ):
        r = i // src_cols
        c = i % src_cols
        cell = im.crop( (c * cell_w, r * cell_h, (c + 1) * cell_w, (r + 1) * cell_h) )
        band = cell.crop( (crop_x0, 0, crop_x0 + crop_w, cell_h) )
        nc = i % new_cols
        nr = i // new_cols
        canvas.paste( band, (nc * crop_w, nr * cell_h) )
    canvas.save( out_path )
    print( f"{src_path}: native {src_cols}x{src_rows} cell {cell_w}x{cell_h} -> "
           f"{out_path} grid {new_cols}x{new_rows} cell {crop_w}x{cell_h} "
           f"canvas {canvas.size} (cropped x=[{crop_x0},{crop_x0+crop_w}) per frame)" )


if __name__ == "__main__":
    if len( sys.argv ) != 2:
        print( __doc__ )
        sys.exit( 1 )
    src = sys.argv[1]
    out = os.path.join( os.path.dirname( __file__ ), "..", "assets", "graphics" )

    repack( os.path.join( src, "fasterdave", "Character_character_climb.png" ), 1, 15,
            os.path.join( out, "fasterdave_climb.png" ), 4, 4 )
    repack( os.path.join( src, "fasterdave", "Character_character_idle.png" ), 1, 15,
            os.path.join( out, "fasterdave_idle.png" ), 4, 4 )
    repack( os.path.join( src, "fasterdave", "Character_character_run.png" ), 1, 7,
            os.path.join( out, "fasterdave_run.png" ), 3, 3 )
    repack( os.path.join( src, "fasterdave", "Character_character_jump_up.png" ), 1, 6,
            os.path.join( out, "fasterdave_jump.png" ), 3, 2 )
    repack_watergrass_band( os.path.join( src, "frog", "watergrass.png" ), 5, 3,
            os.path.join( out, "frog_watergrass.png" ), 216, 224, 3, 5 )
