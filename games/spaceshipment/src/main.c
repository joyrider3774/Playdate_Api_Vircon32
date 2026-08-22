//
//  main.c
//

#include "game.h"
#include "pd_api.h"

// Ported for this dialect: `#ifdef _WINDLL / __declspec(dllexport)` dropped
// (Windows-DLL-export ABI concept, irrelevant on this platform - _WINDLL is
// never defined here anyway); `uint32_t arg` -> `int arg`; `setUpdateCallback`
// needs an explicit `&update` (no bare function name), this dialect's own
// established idiom.
int eventHandler(PlaydateAPI* playdate, PDSystemEvent event, int arg)
{
	if (event == kEventInit) {
		registerSpaceshipmentAssets(); // must run before setup()'s loadImageAtPath()/loadFont() calls - see vircon_assets.c
		setup(playdate);
		playdate->system->setUpdateCallback(&update, NULL);
	}

	return 0;
}
