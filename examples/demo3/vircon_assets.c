/* *****************************************************************************
*  Playdate_Api_Vircon32: "examples/demo3/vircon_assets.c"                     *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI - this is the build-time asset-             *
*  registration bridge every real game/example in this project needs, since   *
*  Vircon32 has no runtime "load an image from a path" opcode at all: every    *
*  bitmap must be baked into the ROM at build time (a <texture> entry in this  *
*  demo's own demo3.xml, in DECLARATION ORDER = texture ID) and given a real   *
*  path STRING here so the game's own loadBitmap()/loadBitmapTable() calls -   *
*  otherwise unmodified, exactly like real Playdate source - can look it up    *
*  by that same string at runtime. See shim/pd_impl_bitmap.h's own header      *
*  comment for the full story on why this bridge exists on this platform.     *
*                                                                              *
*  Texture IDs below MUST match demo3.xml's <texture> declaration order       *
*  exactly (0 = icon.vtex, 1 = frames.vtex, 2 = minisans.vtex) - keep the      *
*  three in sync if any changes.                                              *
***************************************************************************** */

#include "font_data.h"

void registerDemo3Assets( void )
{
    // a single 32x32 image - one region (regionID 0) covering the WHOLE
    // texture, since icon.png bakes to its own dedicated texture with
    // nothing else sharing it. (minX,minY)=(0,0) is where in the texture
    // this image's pixels start - always (0,0) for a single-image texture,
    // but would differ for an image packed into a shared atlas alongside
    // others.
    pd_impl_gfx_registerBitmap( "icon", 0, 0, 0, 0, 32, 32 );

    // a 4-frame horizontal strip - registered as a real LCDBitmapTable so
    // loadBitmapTable()/getTableBitmap() can address each frame by index
    // (0..3) without any runtime cropping (this shim can't crop a ROM
    // texture at draw time - see CLAUDE.md's many "DrawBitmapSrcRec"
    // entries for why every real port had to convert a runtime-crop trick
    // to a real baked table exactly like this). 4 columns x 1 row, 32x32
    // per cell, starting at (0,0) - matches frames.png's own native
    // 128x32 layout exactly, no reflow needed (small enough to fit
    // Vircon32's 1024x1024 max texture size as-is).
    pd_impl_gfx_registerBitmapTable( "frames", 1, 0, 4, 1, 0, 0, 32, 32 );

    // a real registered custom font - the SAME asset-registration bridge
    // as the two bitmaps above, since a font is just a glyph-atlas bitmap
    // plus a per-glyph width table under the hood (shim/pd_impl_text.h).
    // texture ID 2, 16 cols x 6 rows, cell 9x10, ASCII 32..126 (95 glyphs).
    pd_impl_gfx_registerFont( "minisans", 2, 0, 32, 95, 16, 6, 0, 0, 9, 10, kMiniSansWidths );
}
