#include "pd_api.h"

#include "game.h"

// Ported for the Vircon32 dialect: `#include <stdio.h>`/`<stdlib.h>`
// dropped (unused here beyond what game.h/pd_api.h already bring in); no
// stdint.h (`uint32_t arg` -> `int arg`); `#ifdef _WINDLL`/
// `__declspec(dllexport)` dropped (Windows-DLL-export ABI concept,
// irrelevant on this platform - _WINDLL is never defined here anyway, so
// this was dead code); `Update` needs an explicit `&Update` (no bare
// function name) for setUpdateCallback, this dialect's own established
// idiom (see games/bullethell/src/main.c for the identical pattern).
int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, int arg)
{
	if ( event == kEventInit )
	{
		registerStellaratorAssets(); // must run before InitGame()'s loadImageAtPath()/loadFont() calls - see vircon_assets.c
		InitGame(playdate);
		playdate->display->setRefreshRate(30);
		playdate->system->setUpdateCallback(&Update, NULL);
	}
	else if (event == kEventTerminate)
	{
		CleanupGame();
	}

	return 0;
}
