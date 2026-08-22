//
// current_level.c
//
#include "current_level.h"
#include "../level/level.h" // for loadLevel()
#include "../utils/alerts.h"
#include "../utils/game_state.h"
#include "../utils/pd_pointer.h"
#include "levels.h"
#include "progress.h"

int selectedLevel = 0;

void attemptLevel(void) { increaseLevelAttemptCount(selectedLevel); }
void markLevelComplete(void) { markLevelCompleted(selectedLevel + 1); }

void goToSelectedLevel(void)
{
	loadLevel(selectedLevel);
	gameState = kStateAiming;
}

void goToNextLevel(void)
{
	removeAlert();
	if (selectedLevel + 1 >= getLevelsLen()) {
		gameState = kStateLevelSelect;
		sys->removeAllMenuItems();
		return;
	}
	selectedLevel += 1;

	goToSelectedLevel();
}

bool isLastLevel(void) { return selectedLevel == getLevelsLen() - 1; }
