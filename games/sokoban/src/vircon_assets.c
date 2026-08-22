/* *****************************************************************************
*  games/sokoban/src/vircon_assets.c                                          *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original sokoban      *
*  source - added for this port, nothing upstream was edited to need it.      *
*  Bridges this port's build-time-baked textures/sounds to the exact path     *
*  strings the (mildly-edited, see src/*.c's own header comments) game code   *
*  passes to loadBitmap()/loadBitmapTable()/loadFont()/sample->load() at      *
*  runtime - see pd_impl_bitmap.h/pd_impl_text.h/pd_impl_sound.h for why this  *
*  asset-registration bridge exists on this platform at all. Texture/sound    *
*  IDs below match sokoban.xml's <texture>/<sound> declaration order exactly   *
*  - keep the two in sync if either changes.                                 *
*                                                                              *
*  `fonts/Roboto-Black-*` are the game's own real bundled fonts (12/16/24     *
*  point) - the glyph-strip PNGs and per-glyph width tables both come from    *
*  the real Playdate `.fnt`/`-table-WxH.png` assets bundled alongside this    *
*  project's own Playdate_Api_SDL2 reference for this exact game              *
*  (`Playdate_Api_SDL2/Source_sokoban/fonts/`), see font_data.h's own header   *
*  comment. Only the first 6 rows (96 cells >= 95 ASCII glyphs actually used)  *
*  of each table are baked - the 16pt/24pt tables' full height (1100px/1595px) *
*  exceeds Vircon32's 1024px max texture dimension outright (same real,       *
*  build-blocking constraint documented for games/playing-with-blocks' own     *
*  font), and every table only needs the first 95 cells regardless.          *
***************************************************************************** */

#include "font_data.h"

void registerSokobanAssets( void )
{
    pd_impl_gfx_registerBitmap( "graphics/floor", 0, 0, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmap( "graphics/wall", 1, 0, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmap( "graphics/spot", 2, 0, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmap( "graphics/empty", 3, 0, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmap( "graphics/background", 4, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "graphics/titlescreen", 5, 0, 0, 0, 400, 240 );

    // registered as real bitmap TABLES (16 and 2 frames, 16x16 cells) - see
    // CWorldPart.c's own header comment for why plain bitmaps + a runtime
    // crop doesn't work on this shim
    pd_impl_gfx_registerBitmapTable( "graphics/player", 6, 0, 16, 1, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmapTable( "graphics/box", 7, 0, 2, 1, 0, 0, 16, 16 );

    // texture IDs 8/9/10, 16 columns x 6 rows, ASCII 32..126
    pd_impl_gfx_registerFont( "fonts/Roboto-Black-12", 8, 0, 32, 95, 16, 6, 0, 0, 15, 15, kFont12Widths );
    pd_impl_gfx_registerFont( "fonts/Roboto-Black-16", 9, 0, 32, 95, 16, 6, 0, 0, 20, 20, kFont16Widths );
    pd_impl_gfx_registerFont( "fonts/Roboto-Black-24", 10, 0, 32, 95, 16, 6, 0, 0, 30, 29, kFont24Widths );

    pd_impl_snd_registerSound( "sound/stageend", 0 );
    pd_impl_snd_registerSound( "sound/error", 1 );
    pd_impl_snd_registerSound( "sound/select", 2 );
    pd_impl_snd_registerSound( "sound/menu", 3 );
    pd_impl_snd_registerSound( "sound/back", 4 );
    pd_impl_snd_registerSound( "sound/move", 5 );
    pd_impl_snd_registerSound( "music/title", 6 );
    pd_impl_snd_registerSound( "music/041415calmbgm", 7 );
    pd_impl_snd_registerSound( "music/periwinkle", 8 );
    pd_impl_snd_registerSound( "music/Puzzle_Game_3", 9 );
}
