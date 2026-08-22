/* *****************************************************************************
*  games/formula1/src/main.c                                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original main.c (the real Playdate `eventHandler`). Dropped    *
*  the `#include <stdio.h>`/`<stdlib.h>` (unused beyond what pd_api.h/        *
*  commonvars.h/maingameloop.h already bring in) and the                     *
*  `#ifdef _WINDLL __declspec(dllexport) #endif` block (dead code on this     *
*  platform - `_WINDLL` is never defined here, and there's no DLL-export ABI  *
*  concept at all - matches every other port in this project, e.g.            *
*  games/stellarator/src/main.c). `uint32_t arg` -> `int arg` (no stdint.h    *
*  here). `mainLoop` needs an explicit `&mainLoop` for `setUpdateCallback`    *
*  (mandatory `&function` idiom for function-pointer assignment on this       *
*  platform).                                                                 *
*                                                                              *
*  Added one call not in upstream: `registerFormula1Assets()` (NOT part of    *
*  the real PlaydateAPI - see src/vircon_assets.c) MUST run before            *
*  `setupGame()`'s `preloadImages()`/`initSound()` calls, since those resolve *
*  `loadBitmap`/`loadBitmapTable`/`loadIntoPlayer` path strings against the   *
*  table this call populates.                                                 *
*                                                                              *
*  `playdate->graphics->setDrawOffset((400 - 320) >> 1, ((240 - 240) >> 1))`  *
*  is kept EXACTLY as upstream wrote it - centers this game's 320-wide        *
*  logical play area on Playdate's 400-wide screen - and this is a real,      *
*  working call on this shim (confirmed since the waternet port; the         *
*  shim's own PD_SCREEN_OFFSET_X/Y machinery picks it up automatically for    *
*  every subsequent draw call), so it needed no substitution the way some     *
*  other ports' `display->setOffset` calls have.                              *
***************************************************************************** */

int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, int arg)
{

	if ( event == kEventInit )
	{
		setPDPtr(playdate);

		// bake-time asset bridge (NOT part of upstream) - must run before
		// setupGame()'s preloadImages()/initSound() calls, see
		// src/vircon_assets.c's own header comment
		registerFormula1Assets();

		playdate->display->setRefreshRate(FRAMERATE);
		playdate->graphics->setDrawOffset((400 - 320) >> 1, ((240 - 240) >> 1));
		playdate->system->setUpdateCallback(&mainLoop, NULL);
		setupGame();
	}

	if ( event == kEventTerminate)
	{
		terminateGame();
	}

	return 0;
}
