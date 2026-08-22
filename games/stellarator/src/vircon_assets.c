/* *****************************************************************************
*  games/stellarator/src/vircon_assets.c                                       *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original Bifusion/    *
*  Stellarator source (https://github.com/.../Playdate-Stellarator) - added   *
*  for this port, nothing upstream was edited to need it. Bridges this port's *
*  build-time-baked textures/sounds to the exact path strings the (mildly-    *
*  edited, see src/game.c's own comment on the audio call sites) game code    *
*  passes to loadImageAtPath()/loadFont()/sound->sample->load() at runtime -  *
*  see pd_impl_bitmap.h/pd_impl_text.h/pd_impl_sound.h for why this asset-    *
*  registration bridge exists on this platform at all (no runtime file       *
*  loading of images/sounds/fonts is possible; everything must be baked into *
*  the ROM at build time and addressed by a fixed integer ID). Texture IDs   *
*  below match stellarator.xml's <texture> declaration order exactly (29     *
*  individual images + 1 font strip = 30 textures, alphabetical by filename, *
*  then the font last) - keep the two in sync if either changes. Sound IDs   *
*  match <sound> declaration order against the WAV files baked by            *
*  tools/gen_sounds.py (see that script's header for why these are baked     *
*  offline instead of synthesized at runtime like the original game does).  *
***************************************************************************** */
#include "font_data.h"
// *****************************************************************************

void registerStellaratorAssets(void)
{
    pd_impl_gfx_registerBitmap( "images/Arrow", 0, 0, 0, 0, 64, 64 );
    pd_impl_gfx_registerBitmap( "images/AtomHLa", 1, 0, 0, 0, 64, 64 );
    pd_impl_gfx_registerBitmap( "images/AtomHLb", 2, 0, 0, 0, 64, 64 );
    pd_impl_gfx_registerBitmap( "images/AtomHLc", 3, 0, 0, 0, 64, 64 );
    pd_impl_gfx_registerBitmap( "images/Ball16", 4, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/Ball2", 5, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/Ball32", 6, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/Ball4", 7, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/Ball64", 8, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/Ball8", 9, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/Ball_Selected0", 10, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/Ball_Selected1", 11, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/Ball_Selected2", 12, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/Explosion1", 13, 0, 0, 0, 64, 64 );
    pd_impl_gfx_registerBitmap( "images/Explosion2", 14, 0, 0, 0, 64, 64 );
    pd_impl_gfx_registerBitmap( "images/Explosion3", 15, 0, 0, 0, 64, 64 );
    pd_impl_gfx_registerBitmap( "images/Explosion4", 16, 0, 0, 0, 64, 64 );
    pd_impl_gfx_registerBitmap( "images/Explosion5", 17, 0, 0, 0, 64, 64 );
    pd_impl_gfx_registerBitmap( "images/MarkerMenu", 18, 0, 0, 0, 16, 16 );
    pd_impl_gfx_registerBitmap( "images/MenuBG", 19, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/MenuFrame", 20, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/RadLogo", 21, 0, 0, 0, 128, 128 );
    pd_impl_gfx_registerBitmap( "images/Socket", 22, 0, 0, 0, 32, 32 );
    pd_impl_gfx_registerBitmap( "images/StageBG", 23, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/StageOveraly_Damage0", 24, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/StageOveraly_Damage1", 25, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/StageOveraly_Damage2", 26, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/StageOveraly_Damage3", 27, 0, 0, 0, 400, 240 );
    pd_impl_gfx_registerBitmap( "images/Title", 28, 0, 0, 0, 256, 64 );

    // font-full-circle-table-12-15.png: 192x90, cell 12x15 -> 16 columns x
    // 6 rows = 96 cells. Only the first 95 (ASCII 32 space .. 126 ~,
    // row-major) are ever looked up - the 96th cell (an ellipsis glyph,
    // outside ASCII range) is baked into the texture but never referenced,
    // since this game only ever draws text via kASCIIEncoding.
    pd_impl_gfx_registerFont( "fonts/font-full-circle", 29, 0, 32, 95, 16, 6, 0, 0, 12, 15, kFontGlyphWidths );

    pd_impl_snd_registerSound( "sound/menuselect", 0 );
    pd_impl_snd_registerSound( "sound/menuclick", 1 );
    pd_impl_snd_registerSound( "sound/grabempty", 2 );
    pd_impl_snd_registerSound( "sound/grabfull", 3 );
    pd_impl_snd_registerSound( "sound/shoot", 4 );
    pd_impl_snd_registerSound( "sound/mergefail", 5 );
    pd_impl_snd_registerSound( "sound/mergedone", 6 );
    pd_impl_snd_registerSound( "sound/gameover", 7 );
    pd_impl_snd_registerSound( "sound/countdown3", 8 );
    pd_impl_snd_registerSound( "sound/countdown2", 9 );
    pd_impl_snd_registerSound( "sound/countdown1", 10 );
}
