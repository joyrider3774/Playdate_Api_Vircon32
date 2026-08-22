/* *****************************************************************************
*  games/formula1/src/vircon_assets.c                                         *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original formula1    *
*  source - added for this port, nothing upstream was edited to need it.      *
*  Bridges this port's build-time-baked textures/sounds to the exact path     *
*  strings the (mildly-edited, see src/maingameloop.c/src/sound.c's own       *
*  header comments) game code passes to loadBitmap()/loadBitmapTable()/       *
*  loadIntoPlayer() at runtime - see pd_impl_bitmap.h/pd_impl_sound.h for     *
*  why this asset-registration bridge exists on this platform at all (no      *
*  runtime file loading of images/sounds is possible; everything must be      *
*  baked into the ROM at build time and addressed by a fixed integer ID).     *
*  Texture IDs below match formula1.xml's <texture> declaration order         *
*  exactly; sound IDs match its <sound> order - keep all three in sync if     *
*  any change.                                                                *
*                                                                              *
*  A real, already-shipped NATIVE (non-Playdate) Vircon32 port of this exact  *
*  game exists (https://github.com/joyrider3774/formula1_vircon32,            *
*  C:\github\formula1_vircon32) by the same author, and its own src/texture.h *
*  confirms the technique used here directly: `bigfont-table-24-24.png`/      *
*  `lcdfont-table-8-8.png` are single-COLUMN sprite strips (the image width   *
*  equals one cell's width) - its own `newTexture()` calls                    *
*  `define_region_matrix(...,1,numFrames,0)` (1 column x numFrames rows) for  *
*  the identical source PNGs this port also bakes. `pd_impl_gfx_registerBitmapTable`*
*  below reproduces that exact grid shape. (The native port's own asset       *
*  layout/positions/font tile-index mapping are otherwise NOT reused here -   *
*  it's a different, from-scratch 640x360-native rewrite of the game, not     *
*  upstream's actual Playdate source; this port follows the real              *
*  formula1_playdate source's own coordinate system and printfuncs.c tile     *
*  mapping instead, letterboxed into Playdate's native 400x240 the same way   *
*  every other port in this project handles the Playdate/Vircon32 aspect      *
*  mismatch.)                                                                 *
*                                                                              *
*  Both `bigfont-table-24-24.png` (24x984) and `lcdfont-table-8-8.png`        *
*  (8x328) fit comfortably under Vircon32's 1024px max texture dimension, so  *
*  neither needed the grid-reflow some other ports' taller tables have        *
*  needed (see CLAUDE.md's playing-with-blocks/waternet entries).             *
***************************************************************************** */

void registerFormula1Assets(void)
{
    pd_impl_gfx_registerBitmap( "images/background", 0, 0, 0, 0, 320, 240 );

    // bigfont-table-24-24.png: 24 wide x 984 tall = 41 stacked 24x24 frames,
    // 1 column x 41 rows (see this file's own header comment above)
    pd_impl_gfx_registerBitmapTable( "images/bigfont", 1, 0, 1, 41, 0, 0, 24, 24 );

    // lcdfont-table-8-8.png: 8 wide x 328 tall = 41 stacked 8x8 frames, same
    // 1-column layout
    pd_impl_gfx_registerBitmapTable( "images/lcdfont", 2, 0, 1, 41, 0, 0, 8, 8 );

    pd_impl_gfx_registerBitmap( "images/enemy", 3, 0, 0, 0, 36, 36 );
    pd_impl_gfx_registerBitmap( "images/player", 4, 0, 0, 0, 36, 36 );

    pd_impl_snd_registerSound( "sound/tick", 0 );
    pd_impl_snd_registerSound( "sound/crash", 1 );
}
