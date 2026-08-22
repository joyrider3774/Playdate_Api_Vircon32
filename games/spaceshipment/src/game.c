//
//  game.c
//

#include "game.h"

#include "end_credits/end_credits.h"
#include "level/level.h"
#include "level_select/level_select.h"

#include "utils/alerts.h"
#include "utils/deltatime.h"
#include "utils/game_state.h"
#include "utils/pd_pointer.h"
#include "utils/rensutils.h"
#include "utils/transitions.h"
#include "level/draw_planets.h"

// Main functions

void setup(PlaydateAPI* p)
{
	setupPointer(p); // This sets up the pd api pointer for every file that has access to pd_pointer.h
	setupRensUtils(); // build the ICON_A_STR/ICON_POUND_STR button-icon "strings" - see rensutils.h

	pd->display->setRefreshRate(50);

	setupPlanetTables(); // registers all 8 baked planet-mass-tier textures up front
	setupLevelManager();
	setuplevelSelectMenu();
}

int update(void* ud)
{
	resetDeltaTime();
	gfx->clear(0);

	if (gameState == kStateLevelSelect) {
		levelSelectProcess();
	} else if (gameState == kStateAiming || gameState == kStateFlying || gameState == kStateCrashed ||
			   gameState == kStateReachedTarget) {
		levelProcess();
	} else if (gameState == kStateEndCredits) {
		endCreditsProcess();
	} else {
		sys->error("Unhandled GameState case!");
	}

	drawCurrentAlert();
	drawCurrentTransition();

	return 1;
}
