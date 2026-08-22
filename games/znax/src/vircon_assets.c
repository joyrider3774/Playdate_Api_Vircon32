/* *****************************************************************************
*  games/znax/src/vircon_assets.c                                             *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original znax        *
*  source - added for this port, nothing upstream was edited to need it.      *
*  Bridges this port's build-time-baked textures/sounds to the exact path     *
*  strings the (unmodified) game code passes to loadBitmap()/loadBitmapTable()/ *
*  loadFont()/sample->load()/fileplayer->loadIntoPlayer() at runtime - see    *
*  pd_impl_bitmap.h/pd_impl_text.h/pd_impl_sound.h for why this asset-        *
*  registration bridge exists on this platform at all. Texture/sound IDs      *
*  below match znax.xml's <texture>/<sound> declaration order exactly - keep  *
*  the two in sync if either changes.                                        *
*                                                                              *
*  The font reuses the exact same already-baked Roobert-10-Bold glyph atlas +  *
*  width table as games/bullethell (src/font_data.h is a copy of that         *
*  file) - the real Playdate system font this game's own source already asks *
*  for by its real path, `/System/Fonts/Roobert-10-Bold`, unmodified.        *
***************************************************************************** */

#include "font_data.h"

void registerZnaxAssets( void )
{
    pd_impl_gfx_registerBitmap( "images/timeover", 0, 0, 0, 0, 212, 74 );
    pd_impl_gfx_registerBitmap( "images/highscores", 1, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "images/background", 2, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "images/ready", 3, 0, 0, 0, 164, 79 );
    pd_impl_gfx_registerBitmap( "images/go", 4, 0, 0, 0, 71, 69 );
    pd_impl_gfx_registerBitmap( "images/intro1", 5, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "images/intro2", 6, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "images/titlescreen", 7, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "images/credits", 8, 0, 0, 0, 230, 120 );
    pd_impl_gfx_registerBitmap( "images/cursor", 9, 0, 0, 0, 23, 23 );
    pd_impl_gfx_registerBitmap( "images/play1", 10, 0, 0, 0, 123, 32 );
    pd_impl_gfx_registerBitmap( "images/play2", 11, 0, 0, 0, 123, 32 );
    pd_impl_gfx_registerBitmap( "images/highscores1", 12, 0, 0, 0, 123, 32 );
    pd_impl_gfx_registerBitmap( "images/highscores2", 13, 0, 0, 0, 123, 32 );
    pd_impl_gfx_registerBitmap( "images/credits1", 14, 0, 0, 0, 123, 32 );
    pd_impl_gfx_registerBitmap( "images/credits2", 15, 0, 0, 0, 123, 32 );
    pd_impl_gfx_registerBitmap( "images/selectgame", 16, 0, 0, 0, 208, 38 );
    pd_impl_gfx_registerBitmap( "images/fixedtimer1", 17, 0, 0, 0, 208, 37 );
    pd_impl_gfx_registerBitmap( "images/fixedtimer2", 18, 0, 0, 0, 208, 37 );
    pd_impl_gfx_registerBitmap( "images/relativetimer1", 19, 0, 0, 0, 208, 37 );
    pd_impl_gfx_registerBitmap( "images/relativetimer2", 20, 0, 0, 0, 208, 37 );

    // registered as a real bitmap TABLE (7 columns x 5 rows, 23x23 cells) -
    // CBlock_Draw already indexes it as Block->Color * 7 + Block->AnimPhase,
    // matching upstream's own use of loadBitmapTable() unmodified
    pd_impl_gfx_registerBitmapTable( "images/blocks", 21, 0, 7, 5, 0, 0, 23, 23 );

    // texture ID 22, 16 columns x 22 rows, cell 12x14, ASCII 32..126 - the
    // real Playdate system font (Roobert-10-Bold), same asset/table as
    // games/bullethell's own registerFont() call, registered under the exact
    // path string znax's own source already calls loadFont() with
    pd_impl_gfx_registerFont( "/System/Fonts/Roobert-10-Bold", 22, 0, 32, 95, 16, 22, 0, 0, 12, 14, kFontGlyphWidths );

    pd_impl_snd_registerSound( "sound/blockselect", 0 );
    pd_impl_snd_registerSound( "sound/delete", 1 );
    pd_impl_snd_registerSound( "sound/error", 2 );
    pd_impl_snd_registerSound( "sound/fiveminute", 3 );
    pd_impl_snd_registerSound( "sound/menu", 4 );
    pd_impl_snd_registerSound( "sound/one", 5 );
    pd_impl_snd_registerSound( "sound/oneminute", 6 );
    pd_impl_snd_registerSound( "sound/readygo", 7 );
    pd_impl_snd_registerSound( "sound/select", 8 );
    pd_impl_snd_registerSound( "sound/three", 9 );
    pd_impl_snd_registerSound( "sound/timeover", 10 );
    pd_impl_snd_registerSound( "sound/two", 11 );
    pd_impl_snd_registerSound( "sound/welcome", 12 );
    pd_impl_snd_registerSound( "music/title", 13 );
}
