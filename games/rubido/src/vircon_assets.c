/* *****************************************************************************
*  games/rubido/src/vircon_assets.c                                           *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original rubido      *
*  source - added for this port, nothing upstream was edited to need it.      *
*  Bridges this port's build-time-baked textures/sounds to the exact path     *
*  strings the (mildly-edited, see src/*.c's own header comments) game code   *
*  passes to loadBitmap()/loadFont()/sample->load() at runtime - see          *
*  pd_impl_bitmap.h/pd_impl_text.h/pd_impl_sound.h for why this asset-        *
*  registration bridge exists on this platform at all. Texture/sound IDs      *
*  below match rubido.xml's <texture>/<sound> declaration order exactly -     *
*  keep the two in sync if either changes.                                    *
***************************************************************************** */

#include "font_data.h"

void registerRubidoAssets( void )
{
    pd_impl_gfx_registerBitmap( "graphics/background", 0, 0, 0, 0, 360, 240 );
    // registered as a real bitmap TABLE (7 columns x 1 row, 24x24 cells),
    // not a plain bitmap - see src/cpeg.c's own header comment for why
    pd_impl_gfx_registerBitmapTable( "graphics/peg", 1, 0, 7, 1, 0, 0, 24, 24 );
    pd_impl_gfx_registerBitmap( "graphics/infoveryeasy", 2, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "graphics/infoeasy", 3, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "graphics/infohard", 4, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "graphics/infoveryhard", 5, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "graphics/veryeasy1", 6, 0, 0, 0, 309, 35 );
    pd_impl_gfx_registerBitmap( "graphics/easy1", 7, 0, 0, 0, 242, 35 );
    pd_impl_gfx_registerBitmap( "graphics/hard1", 8, 0, 0, 0, 229, 35 );
    pd_impl_gfx_registerBitmap( "graphics/veryhard1", 9, 0, 0, 0, 308, 35 );
    pd_impl_gfx_registerBitmap( "graphics/credits", 10, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "graphics/titlescreen", 11, 0, 0, 0, 320, 240 );
    pd_impl_gfx_registerBitmap( "graphics/newgame1", 12, 0, 0, 0, 178, 35 );
    pd_impl_gfx_registerBitmap( "graphics/newgame2", 13, 0, 0, 0, 178, 35 );
    pd_impl_gfx_registerBitmap( "graphics/credits1", 14, 0, 0, 0, 125, 32 );
    pd_impl_gfx_registerBitmap( "graphics/credits2", 15, 0, 0, 0, 125, 32 );

    // texture ID 16, 16 columns x 6 rows, cell 20x20, ASCII 32..126
    pd_impl_gfx_registerFont( "fonts/Asheville-Sans-14-Bold/Asheville-Sans-14-Bold", 16, 0, 32, 95, 16, 6, 0, 0, 20, 20, kFontGlyphWidths );

    pd_impl_snd_registerSound( "sounds/select", 0 );
    pd_impl_snd_registerSound( "sounds/good", 1 );
    pd_impl_snd_registerSound( "sounds/wrong", 2 );
    pd_impl_snd_registerSound( "sounds/start", 3 );
    pd_impl_snd_registerSound( "sounds/winner", 4 );
    pd_impl_snd_registerSound( "sounds/loser", 5 );
    pd_impl_snd_registerSound( "music/rubido", 6 );
}
