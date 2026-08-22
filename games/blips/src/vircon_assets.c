/* *****************************************************************************
*  games/blips/src/vircon_assets.c                                            *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original blips        *
*  source - added for this port, nothing upstream was edited to need it.      *
*  Bridges this port's build-time-baked textures/sounds to the exact path     *
*  strings the (mildly-edited, see src/*.c's own header comments) game code   *
*  passes to loadBitmap()/loadBitmapTable()/loadFont()/sample->load() at      *
*  runtime - see pd_impl_bitmap.h/pd_impl_text.h/pd_impl_sound.h for why this  *
*  asset-registration bridge exists on this platform at all. Texture/sound    *
*  IDs below match blips.xml's <texture>/<sound> declaration order exactly    *
*  - keep the two in sync if either changes.                                 *
*                                                                              *
*  `fonts/Roboto-Black-*` reuses games/sokoban's exact already-baked font      *
*  assets (see font_data.h's own header comment - byte-identical glyph atlas,  *
*  same font/point sizes, only the first 6 rows/96 cells of each table are     *
*  baked, matching Vircon32's 1024px max texture dimension).                  *
*                                                                              *
*  `graphics/player`/`player2`/`box`/`wall`/`explosion` are registered as     *
*  real LCDBitmapTables (sprite-strip animation frames), not plain bitmaps -   *
*  see CWorldPart.c's own header comment for why the runtime crop this game    *
*  relies on doesn't work on this shim's drawBitmap for a ROM-texture bitmap.  *
*  `explosion.png` is 128px wide here (8 frames * 16px), NOT upstream's real    *
*  127px asset - the original PNG is 1px short of an exact 8*16 multiple (an   *
*  upstream asset-export artifact, confirmed by direct pixel inspection), so   *
*  the copy under assets/graphics/ was padded with one fully transparent       *
*  column before baking, to give `registerBitmapTable` a clean, evenly-        *
*  divisible frame width - the padding is 1px of transparent margin past the   *
*  last frame's real content, invisible in practice.                          *
***************************************************************************** */

#include "font_data.h"

void registerBlipsAssets( void )
{
    pd_impl_gfx_registerBitmap( "graphics/background", 0, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "graphics/titlescreen", 1, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "graphics/instructions", 2, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "graphics/intro1", 3, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "graphics/intro2", 4, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "graphics/intro3", 5, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "graphics/floor", 6, 0, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmap( "graphics/bomb", 7, 0, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmap( "graphics/diamond", 8, 0, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmap( "graphics/empty", 9, 0, 0, 0, 16, 16 );

    // sprite-strip tables - see this file's own header comment
    pd_impl_gfx_registerBitmapTable( "graphics/player", 10, 0, 16, 1, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmapTable( "graphics/player2", 11, 0, 16, 1, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmapTable( "graphics/box", 12, 0, 5, 1, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmapTable( "graphics/wall", 13, 0, 2, 1, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmapTable( "graphics/explosion", 14, 0, 8, 1, 0, 0, 16, 16 );

    // texture IDs 15/16/17, 16 columns x 6 rows, ASCII 32..126
    pd_impl_gfx_registerFont( "fonts/Roboto-Black-12", 15, 0, 32, 95, 16, 6, 0, 0, 15, 15, kFont12Widths );
    pd_impl_gfx_registerFont( "fonts/Roboto-Black-16", 16, 0, 32, 95, 16, 6, 0, 0, 20, 20, kFont16Widths );
    pd_impl_gfx_registerFont( "fonts/Roboto-Black-24", 17, 0, 32, 95, 16, 6, 0, 0, 30, 29, kFont24Widths );

    pd_impl_snd_registerSound( "sound/stageend", 0 );
    pd_impl_snd_registerSound( "sound/error", 1 );
    pd_impl_snd_registerSound( "sound/select", 2 );
    pd_impl_snd_registerSound( "sound/menu", 3 );
    pd_impl_snd_registerSound( "sound/back", 4 );
    pd_impl_snd_registerSound( "sound/move", 5 );
    pd_impl_snd_registerSound( "sound/explode", 6 );
    pd_impl_snd_registerSound( "sound/collect", 7 );
    pd_impl_snd_registerSound( "music/title", 8 );
}
