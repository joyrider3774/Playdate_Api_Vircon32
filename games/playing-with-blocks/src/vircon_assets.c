/* *****************************************************************************
*  games/playing-with-blocks/src/vircon_assets.c                              *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original Playing     *
*  With Blocks source - added for this port, nothing upstream was edited to   *
*  need it. Bridges this port's build-time-baked textures/sounds to the       *
*  exact path strings the (mildly-edited) game code passes to loadBitmap()/   *
*  loadFont()/sound->sample->load() at runtime - see pd_impl_bitmap.h/        *
*  pd_impl_text.h/pd_impl_sound.h for why this asset-registration bridge      *
*  exists on this platform at all (no runtime file loading of images/fonts/  *
*  sounds is possible; everything must be baked into the ROM at build time    *
*  and addressed by a fixed integer ID). Texture/sound IDs below match        *
*  playing-with-blocks.xml's <texture>/<sound> declaration order exactly -    *
*  keep the two in sync if either changes.                                    *
*                                                                              *
*  The 8 Public-Pixel fonts are registered from the game's OWN real .fnt-     *
*  table PNGs (Source/fonts/public-pixel/PublicPixel-Npt-table-N-N.png) -     *
*  each is a real 16-column glyph grid (128x512 up to 288x1152 depending on   *
*  point size), so no build-time font-baking tool was needed for this port    *
*  (unlike bullethell/pdxlander/stellarator, which each baked a NEW glyph     *
*  atlas from the real Playdate system font's own .fnt+.png pair via a       *
*  one-off Python tool) - only 6 rows of each table are ever registered       *
*  (16*6=96 >= the 95 ASCII glyphs this game actually draws; the source PNGs  *
*  each have far more rows than that, for extended/accented characters this   *
*  game's own text never uses, matching the same "register only what's       *
*  looked up" convention as bullethell/stellarator/kaesugaesu's own fonts).   *
*  Per-glyph advance widths (font_data.h, from tools/fnt_to_widths.py against *
*  the game's own real .fnt metrics files) turn out to be perfectly uniform   *
*  per size - Public Pixel is a monospace pixel font - but are wired in for   *
*  real anyway rather than assumed, since that's what the source data says.  *
***************************************************************************** */

#include "font_data.h"

void registerPlayingWithBlocksAssets( void )
{
    pd_impl_gfx_registerBitmap( "images/title", 0, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/background", 1, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/column", 2, 0, 0, 0, 10, 10 );

    pd_impl_gfx_registerBitmap( "images/blocks/chessboard", 3, 0, 0, 0, 10, 10 );
    pd_impl_gfx_registerBitmap( "images/blocks/eye", 4, 0, 0, 0, 10, 10 );
    pd_impl_gfx_registerBitmap( "images/blocks/box", 5, 0, 0, 0, 10, 10 );
    pd_impl_gfx_registerBitmap( "images/blocks/target-closed", 6, 0, 0, 0, 10, 10 );
    pd_impl_gfx_registerBitmap( "images/blocks/target-open", 7, 0, 0, 0, 10, 10 );
    pd_impl_gfx_registerBitmap( "images/blocks/tracks", 8, 0, 0, 0, 10, 10 );
    pd_impl_gfx_registerBitmap( "images/blocks/tracks-reversed", 9, 0, 0, 0, 10, 10 );

    pd_impl_gfx_registerBitmap( "images/game-over/1", 10, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/game-over/2", 11, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/game-over/3", 12, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/game-over/4", 13, 0, 0, 0, 400, 240 );

    // texture ID, glyph-table PNGs are all 16 columns wide, 6 rows registered
    // (96 cells >= 95 ASCII glyphs actually used), cell size == point size
    pd_impl_gfx_registerFont( "fonts/public-pixel/PublicPixel-8pt", 14, 0, 32, 95, 16, 6, 0, 0, 8, 8, kFontGlyphWidths8 );
    pd_impl_gfx_registerFont( "fonts/public-pixel/PublicPixel-9pt", 15, 0, 32, 95, 16, 6, 0, 0, 9, 9, kFontGlyphWidths9 );
    pd_impl_gfx_registerFont( "fonts/public-pixel/PublicPixel-10pt", 16, 0, 32, 95, 16, 6, 0, 0, 10, 10, kFontGlyphWidths10 );
    pd_impl_gfx_registerFont( "fonts/public-pixel/PublicPixel-11pt", 17, 0, 32, 95, 16, 6, 0, 0, 11, 11, kFontGlyphWidths11 );
    pd_impl_gfx_registerFont( "fonts/public-pixel/PublicPixel-12pt", 18, 0, 32, 95, 16, 6, 0, 0, 12, 12, kFontGlyphWidths12 );
    pd_impl_gfx_registerFont( "fonts/public-pixel/PublicPixel-14pt", 19, 0, 32, 95, 16, 6, 0, 0, 14, 14, kFontGlyphWidths14 );
    pd_impl_gfx_registerFont( "fonts/public-pixel/PublicPixel-16pt", 20, 0, 32, 95, 16, 6, 0, 0, 16, 16, kFontGlyphWidths16 );
    pd_impl_gfx_registerFont( "fonts/public-pixel/PublicPixel-18pt", 21, 0, 32, 95, 16, 6, 0, 0, 18, 18, kFontGlyphWidths18 );

    pd_impl_snd_registerSound( "sounds/8-bit_kick14", 0 );
    pd_impl_snd_registerSound( "sounds/8-bit_perc", 1 );
    pd_impl_snd_registerSound( "sounds/8-bit_whoop", 2 );
    pd_impl_snd_registerSound( "sounds/its-raining-pixels", 3 );
}
