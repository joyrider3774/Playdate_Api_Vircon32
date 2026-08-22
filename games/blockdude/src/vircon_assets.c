/* *****************************************************************************
*  games/blockdude/src/vircon_assets.c                                        *
*  --------------------------------------------------------------------------- *
*  NOT part of the original blockdude_playdate source, and NOT part of the     *
*  real PlaydateAPI - bridges this port's build-time-baked textures/sounds to  *
*  the exact path strings GameFuncs.c/Sound.c pass to                         *
*  loadBitmap()/loadBitmapTable()/loadFont()/sample->load() at runtime, same   *
*  pattern as every other port in this project (see e.g. games/sokoban/src/    *
*  vircon_assets.c's own header comment). Texture/sound IDs below match        *
*  Blockdude.xml's <texture>/<sound> declaration order exactly - keep the two  *
*  in sync if either changes.                                                 *
*                                                                              *
*  Only the "Default" skin is baked (see Defines.h/README's "Scope" section    *
*  for why the other 4 real skins were cut - a cosmetic reskin choice, not     *
*  game content, unlike the level packs). Every tile is a real                *
*  `LCDBitmapTable` (even single-frame ones like Box/Door/Floor) because       *
*  `CWorldPart_Draw` always calls `getTableBitmap` on it - matches the exact   *
*  same "why a table, not a plain bitmap" reasoning as games/sokoban/         *
*  games/rubido's own vircon_assets.c comments.                              *
***************************************************************************** */

#include "font_data.h"

void registerBlockdudeAssets(void)
{
	// tile bitmap tables - "Default" skin, 16x16 cells (player is the only
	// real animation strip: 16 frames, 256x16)
	pd_impl_gfx_registerBitmapTable("graphics/floor", 0, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/player", 1, 0, 16, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/box", 2, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/empty", 3, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/door", 4, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/floorleft", 5, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/floorright", 6, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/earthgrassright", 7, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/earthgrassleft", 8, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/earthleft", 9, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/earthright", 10, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/earthmiddle", 11, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/floatingfloor", 12, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/floatingfloorleft", 13, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/floatingfloorright", 14, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/floatingfloormiddle", 15, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/tower", 16, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/starttower", 17, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/towershaft", 18, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/roof1", 19, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/roof2", 20, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/roofcornerleft", 21, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/roofcornerright", 22, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/roofdownright", 23, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/roofdownleft", 24, 0, 1, 1, 0, 0, 16, 16);
	pd_impl_gfx_registerBitmapTable("graphics/roofcornerboth", 25, 0, 1, 1, 0, 0, 16, 16);

	// full-screen art (400x240)
	pd_impl_gfx_registerBitmap("graphics/intro1", 26, 0, 0, 0, 400, 240);
	pd_impl_gfx_registerBitmap("graphics/intro2", 27, 0, 0, 0, 400, 240);
	pd_impl_gfx_registerBitmap("graphics/intro3", 28, 0, 0, 0, 400, 240);
	pd_impl_gfx_registerBitmap("graphics/intro4", 29, 0, 0, 0, 400, 240);
	pd_impl_gfx_registerBitmap("graphics/titlescreen", 30, 0, 0, 0, 400, 240);

	// fonts - reordered to ASCII 32..126, 16 cols x 6 rows (see font_data.h)
	pd_impl_gfx_registerFont("fonts/Nano", 31, 0, 32, 95, 16, 6, 0, 0, 6, 10, kFontNanoWidths);
	pd_impl_gfx_registerFont("fonts/Mini", 32, 0, 32, 95, 16, 6, 0, 0, 9, 10, kFontMiniWidths);
	pd_impl_gfx_registerFont("fonts/Mini2X", 33, 0, 32, 95, 16, 6, 0, 0, 18, 20, kFontMini2XWidths);

	pd_impl_snd_registerSound("sound/stageend", 0);
	pd_impl_snd_registerSound("sound/select", 1);
	pd_impl_snd_registerSound("sound/menu", 2);
	pd_impl_snd_registerSound("sound/back", 3);
	pd_impl_snd_registerSound("sound/pickup", 4);
	pd_impl_snd_registerSound("sound/drop", 5);
	pd_impl_snd_registerSound("sound/jump", 6);
	pd_impl_snd_registerSound("sound/walk", 7);
	pd_impl_snd_registerSound("sound/fall", 8);
	pd_impl_snd_registerSound("music/title", 9);
}
