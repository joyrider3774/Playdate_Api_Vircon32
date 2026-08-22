/* *****************************************************************************
*  games/retrotime/src/vircon_assets.c                                        *
*  --------------------------------------------------------------------------- *
*  NOT part of the real PlaydateAPI, and NOT part of the original retrotime    *
*  source - bridges this port's build-time-baked textures/sounds to the exact  *
*  path strings the game code passes to CImage_LoadImage()/CAudio_LoadSound()/ *
*  CAudio_LoadMusic()/CFont's own font cache at runtime. Texture/sound IDs      *
*  below match retrotime.xml's <texture>/<sound> declaration order exactly -   *
*  keep the two in sync if either changes.                                    *
*                                                                              *
*  Every image is registered as a real LCDBitmapTable (even single-frame       *
*  ones - columns=1,rows=1) since this port's CImage_LoadImage always does a   *
*  table lookup - see CImage.h's own header comment for why.                  *
*                                                                              *
*  Five sprite sheets needed REPACKING at build time before baking, since      *
*  Vircon32's GPU has a hard 1024x1024 max texture dimension (CLAUDE.md) and    *
*  the real upstream assets exceed it: `fasterdave/Character_character_*.png`  *
*  (single-column strips up to 270x5265 - one axis alone is >5x over budget)   *
*  and `frog/watergrass.png` (2240x48 - a native 5x3 grid whose OWN width      *
*  already exceeds 1024). Re-tiled into denser grids                          *
*  (tools/repack_spritesheets.py, kept for reproducibility) - three needed a   *
*  real resolution downscale (climb/idle/run, since 15-16 frames at their      *
*  native ~270x350 cell size cannot fit in 1024x1024 at ANY grid arrangement -  *
*  the total pixel area itself exceeds the budget, not just one dimension);    *
*  jump (6 frames) and watergrass (a wide-short cell, just needed a 2-wide/    *
*  8-tall grid instead of its cramped native 5x3) fit at full native           *
*  resolution with no quality loss at all. The registered (columns,rows,       *
*  cellW,cellH) below describe the REPACKED grid, not upstream's own layout -  *
*  this shim's frame-index lookup (`getTableBitmap`) only cares that frame i's  *
*  physical cell matches row-major order, not which axis upstream originally   *
*  laid frames out on (see CSprites.c's own header comment - `tilesX`/`tilesY`  *
*  passed at each game's own call sites are vestigial for sizing purposes,     *
*  the registered table's own real per-frame size is what's actually used).    *
***************************************************************************** */

#include "font_data.h"

void registerRetrotimeAssets( void )
{
	int t = 0;
	pd_impl_gfx_registerBitmapTable( "graphics/main/frame", t++, 0, 1, 1, 0, 0, 320, 64 );
	pd_impl_gfx_registerBitmapTable( "graphics/main/medal", t++, 0, 1, 1, 0, 0, 45, 76 );

	pd_impl_gfx_registerBitmapTable( "graphics/fasterdave/background", t++, 0, 1, 1, 0, 0, 400, 240 );
	pd_impl_gfx_registerBitmapTable( "graphics/fasterdave/floortileset", t++, 0, 9, 10, 0, 0, 64, 64 );
	pd_impl_gfx_registerBitmapTable( "graphics/fasterdave/ladder", t++, 0, 1, 1, 0, 0, 51, 166 );
	pd_impl_gfx_registerBitmapTable( "graphics/fasterdave/Character_character_climb", t++, 0, 4, 4, 0, 0, 196, 256 );
	pd_impl_gfx_registerBitmapTable( "graphics/fasterdave/Character_character_run", t++, 0, 3, 3, 0, 0, 247, 341 );
	pd_impl_gfx_registerBitmapTable( "graphics/fasterdave/Character_character_idle", t++, 0, 4, 4, 0, 0, 178, 256 );
	pd_impl_gfx_registerBitmapTable( "graphics/fasterdave/Character_character_jump_up", t++, 0, 3, 2, 0, 0, 264, 346 );
	pd_impl_gfx_registerBitmapTable( "graphics/fasterdave/enemy", t++, 0, 3, 4, 0, 0, 32, 32 );
	pd_impl_gfx_registerBitmapTable( "graphics/fasterdave/orbs", t++, 0, 5, 1, 0, 0, 128, 128 );
	pd_impl_gfx_registerBitmapTable( "graphics/fasterdave/key", t++, 0, 1, 1, 0, 0, 64, 31 );

	pd_impl_gfx_registerBitmapTable( "graphics/blockstacker/background", t++, 0, 1, 1, 0, 0, 400, 240 );

	pd_impl_gfx_registerBitmapTable( "graphics/breakout/background", t++, 0, 1, 1, 0, 0, 400, 240 );
	pd_impl_gfx_registerBitmapTable( "graphics/breakout/paddle", t++, 0, 1, 1, 0, 0, 32, 8 );
	pd_impl_gfx_registerBitmapTable( "graphics/breakout/ball", t++, 0, 1, 1, 0, 0, 10, 10 );
	pd_impl_gfx_registerBitmapTable( "graphics/breakout/blocks", t++, 0, 6, 1, 0, 0, 64, 16 );

	pd_impl_gfx_registerBitmapTable( "graphics/frog/background", t++, 0, 1, 1, 0, 0, 400, 240 );
	pd_impl_gfx_registerBitmapTable( "graphics/frog/player", t++, 0, 3, 4, 0, 0, 32, 32 );
	// Real bug fix (see CGameFrog.c's own header comment / CLAUDE.md /
	// games/retrotime/README.md): the cell here is no longer watergrass.png's
	// native 448x16 - it's a pre-cropped 224x16 "playfield band" (exactly
	// CGameFrog_playerspeed*numcols wide) per frame, still 15 logical frames
	// (tilenr 0/5-9/10 unchanged) row-major over a 3x5 physical grid instead
	// of native 5x3 - see tools/repack_spritesheets.py's
	// repack_watergrass_band() for the exact derivation/regeneration.
	pd_impl_gfx_registerBitmapTable( "graphics/frog/watergrass", t++, 0, 3, 5, 0, 0, 224, 16 );
	pd_impl_gfx_registerBitmapTable( "graphics/frog/carblue", t++, 0, 2, 1, 0, 0, 39, 29 );
	pd_impl_gfx_registerBitmapTable( "graphics/frog/garbagetruck", t++, 0, 2, 1, 0, 0, 33, 29 );
	pd_impl_gfx_registerBitmapTable( "graphics/frog/ambulance", t++, 0, 2, 1, 0, 0, 33, 29 );
	pd_impl_gfx_registerBitmapTable( "graphics/frog/taxi", t++, 0, 2, 1, 0, 0, 39, 29 );
	pd_impl_gfx_registerBitmapTable( "graphics/frog/police", t++, 0, 2, 1, 0, 0, 37, 29 );
	pd_impl_gfx_registerBitmapTable( "graphics/frog/waterplant", t++, 0, 2, 1, 0, 0, 16, 16 );
	pd_impl_gfx_registerBitmapTable( "graphics/frog/apple", t++, 0, 1, 1, 0, 0, 16, 16 );
	pd_impl_gfx_registerBitmapTable( "graphics/frog/lemon", t++, 0, 1, 1, 0, 0, 16, 16 );
	pd_impl_gfx_registerBitmapTable( "graphics/frog/cherry", t++, 0, 1, 1, 0, 0, 16, 16 );

	pd_impl_gfx_registerBitmapTable( "graphics/invaders/background", t++, 0, 1, 1, 0, 0, 400, 240 );
	pd_impl_gfx_registerBitmapTable( "graphics/invaders/bullet", t++, 0, 2, 1, 0, 0, 16, 10 );
	pd_impl_gfx_registerBitmapTable( "graphics/invaders/explosion", t++, 0, 7, 1, 0, 0, 80, 80 );
	pd_impl_gfx_registerBitmapTable( "graphics/invaders/asteroid-01", t++, 0, 1, 1, 0, 0, 67, 63 );
	pd_impl_gfx_registerBitmapTable( "graphics/invaders/enemy1", t++, 0, 5, 1, 0, 0, 48, 48 );
	pd_impl_gfx_registerBitmapTable( "graphics/invaders/enemy2", t++, 0, 4, 1, 0, 0, 48, 48 );
	pd_impl_gfx_registerBitmapTable( "graphics/invaders/enemy3", t++, 0, 4, 1, 0, 0, 48, 48 );
	pd_impl_gfx_registerBitmapTable( "graphics/invaders/player", t++, 0, 5, 1, 0, 0, 48, 48 );

	pd_impl_gfx_registerBitmapTable( "graphics/pang/background", t++, 0, 1, 1, 0, 0, 400, 240 );
	pd_impl_gfx_registerBitmapTable( "graphics/pang/character", t++, 0, 12, 8, 0, 0, 52, 72 );
	pd_impl_gfx_registerBitmapTable( "graphics/pang/weapon", t++, 0, 1, 2, 0, 0, 800, 33 );
	pd_impl_gfx_registerBitmapTable( "graphics/pang/ball", t++, 0, 1, 1, 0, 0, 45, 45 );

	// fonts - texture IDs continue from t, 16 columns x 6 rows, ASCII 32..126
	pd_impl_gfx_registerFont( "fonts/Roboto-Regular_11", t++, 0, 32, 95, 16, 6, 0, 0, 12, 13, kFont11Widths );
	pd_impl_gfx_registerFont( "fonts/Roboto-Regular_12", t++, 0, 32, 95, 16, 6, 0, 0, 13, 14, kFont12Widths );
	pd_impl_gfx_registerFont( "fonts/Roboto-Regular_13", t++, 0, 32, 95, 16, 6, 0, 0, 14, 15, kFont13Widths );
	pd_impl_gfx_registerFont( "fonts/Roboto-Regular_16", t++, 0, 32, 95, 16, 6, 0, 0, 19, 20, kFont16Widths );
	pd_impl_gfx_registerFont( "fonts/Roboto-Regular_20", t++, 0, 32, 95, 16, 6, 0, 0, 24, 25, kFont20Widths );
	pd_impl_gfx_registerFont( "fonts/Roboto-Regular_23", t++, 0, 32, 95, 16, 6, 0, 0, 27, 28, kFont23Widths );
	pd_impl_gfx_registerFont( "fonts/Roboto-Regular_26", t++, 0, 32, 95, 16, 6, 0, 0, 31, 32, kFont26Widths );

	int s = 0;
	pd_impl_snd_registerSound( "sound/blockstacker/drop", s++ );
	pd_impl_snd_registerSound( "sound/blockstacker/lineclear", s++ );
	pd_impl_snd_registerSound( "sound/blockstacker/rotate", s++ );
	pd_impl_snd_registerSound( "sound/breakout/bat", s++ );
	pd_impl_snd_registerSound( "sound/breakout/brick", s++ );
	pd_impl_snd_registerSound( "sound/common/coin", s++ );
	pd_impl_snd_registerSound( "sound/common/die", s++ );
	pd_impl_snd_registerSound( "sound/common/one", s++ );
	pd_impl_snd_registerSound( "sound/common/oneminute", s++ );
	pd_impl_snd_registerSound( "sound/common/readygo", s++ );
	pd_impl_snd_registerSound( "sound/common/succes", s++ );
	pd_impl_snd_registerSound( "sound/common/three", s++ );
	pd_impl_snd_registerSound( "sound/common/timeover", s++ );
	pd_impl_snd_registerSound( "sound/common/two", s++ );
	pd_impl_snd_registerSound( "sound/frog/move", s++ );
	pd_impl_snd_registerSound( "sound/invaders/enemydeath", s++ );
	pd_impl_snd_registerSound( "sound/invaders/enemyshoot", s++ );
	pd_impl_snd_registerSound( "sound/invaders/playerdeath", s++ );
	pd_impl_snd_registerSound( "sound/invaders/playershoot", s++ );
	pd_impl_snd_registerSound( "sound/main/back", s++ );
	pd_impl_snd_registerSound( "sound/main/confirm", s++ );
	pd_impl_snd_registerSound( "sound/main/score", s++ );
	pd_impl_snd_registerSound( "sound/main/select", s++ );
	pd_impl_snd_registerSound( "sound/pang/pop", s++ );
	pd_impl_snd_registerSound( "sound/pang/shoot", s++ );
	pd_impl_snd_registerSound( "sound/ramit/hit", s++ );
	pd_impl_snd_registerSound( "sound/ramit/shoot", s++ );
	pd_impl_snd_registerSound( "sound/snakey/food", s++ );

	pd_impl_snd_registerSound( "music/blockstacker/music", s++ );
	pd_impl_snd_registerSound( "music/breakout/music", s++ );
	pd_impl_snd_registerSound( "music/fasterdave/music", s++ );
	pd_impl_snd_registerSound( "music/frog/music", s++ );
	pd_impl_snd_registerSound( "music/invaders/music", s++ );
	pd_impl_snd_registerSound( "music/main/music", s++ );
	pd_impl_snd_registerSound( "music/pang/music", s++ );
	pd_impl_snd_registerSound( "music/ramit/music", s++ );
	pd_impl_snd_registerSound( "music/snakey/music", s++ );
}
