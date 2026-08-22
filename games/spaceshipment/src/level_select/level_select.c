//
//  level_select.c
//
#include "level_select.h"
#include "../level/level.h"
#include "../utils/alerts.h" // For removing alert in goToNextLevel
#include "../utils/animation.h"
#include "../utils/audio.h"
#include "../utils/enginesound.h" // replaces the real PDSynth `selectionChangeSound` - see this header's own comment
#include "../utils/deltatime.h"
#include "../utils/fonts.h"
#include "../utils/game_state.h"
#include "../utils/pd_pointer.h"
#include "../utils/rensutils.h"
#include "../utils/transitions.h"

#include "background.h"
#include "current_level.h"
#include "draw.h"
#include "levels.h" // level_select.c has to be modified to react to any changes made to the list of levels
#include "progress.h"

float crankChangeSinceSelectionChange = 0.0;
float framesSinceSelectionChange = 0; // for text visibility
Animation selectionChangeAnimation = newAnimation(8, 0.002);
int lastPosX = -2000;
int lastPosY = -2000;
bool justLaunched = true;

SamplePlayer* launchPlayer = NULL;
AudioSample* launchSound = NULL;

void changeSelectedWithDPad(PDButtons pushed)
{
	int prev = selectedLevel - 1;
	if (prev < 0) prev = 0;

	int next = selectedLevel + 1;
	if (next >= getLevelsLen()) next = getLevelsLen() - 1;

	if (pushed & kButtonUp) {
		if (getLevel(prev)->y < getLevel(next)->y) {
			selectedLevel += -1;
		} else {
			selectedLevel += 1;
		}
	}
	if (pushed & kButtonDown) {
		if (getLevel(prev)->y > getLevel(next)->y) {
			selectedLevel += -1;
		} else {
			selectedLevel += 1;
		}
	}
	if (pushed & kButtonLeft) {
		if (getLevel(prev)->x < getLevel(next)->x) {
			selectedLevel += -1;
		} else {
			selectedLevel += 1;
		}
	}
	if (pushed & kButtonRight) {
		if (getLevel(prev)->x > getLevel(next)->x) {
			selectedLevel += -1;
		} else {
			selectedLevel += 1;
		}
	}
}

void changeSelectedWithCrank(void)
{
	crankChangeSinceSelectionChange += sys->getCrankChange();

	int clickDegrees = 60;

	int clickCount = 0;
	while (crankChangeSinceSelectionChange > clickDegrees) {
		clickCount += 1;
		crankChangeSinceSelectionChange -= clickDegrees;
	}
	while (crankChangeSinceSelectionChange < -clickDegrees) {
		clickCount -= 1;
		crankChangeSinceSelectionChange += clickDegrees;
	}

	selectedLevel += clickCount;
}

void processLevelSelectInput(void)
{
	PDButtons pushed;
	sys->getButtonState(NULL, &pushed, NULL);

	if (justLaunched) {
		if (pushed & kButtonA) {
			justLaunched = false;
			playSelectionBlip(80);
			crankChangeSinceSelectionChange = 0;
			framesSinceSelectionChange = 0;
			startAnimation(&selectionChangeAnimation);
		}
		return;
	}

	int oldSelected = selectedLevel;
	changeSelectedWithDPad(pushed);
	changeSelectedWithCrank();
	clamp(&selectedLevel, 0, getLevelsLen() - 1);

	if (oldSelected != selectedLevel) {
		if (selectedLevel < oldSelected) {
			playSelectionBlip(60);
		} else {
			playSelectionBlip(80);
		}
		lastPosX = getLevel(oldSelected)->x;
		lastPosY = getLevel(oldSelected)->y;
		crankChangeSinceSelectionChange = 0;
		framesSinceSelectionChange = 0;
		startAnimation(&selectionChangeAnimation);
	}

	if (pushed & kButtonA && isLevelUnlocked(selectedLevel)) {
		transitionTo(&goToSelectedLevel);
		playClickSound();

		// Launch sound
		if (launchPlayer == NULL) launchPlayer = snd->sampleplayer->newPlayer();
		if (launchSound == NULL) launchSound = snd->sample->load("sounds/launch.wav");
		playSample(launchPlayer, launchSound);
	}
}

// Public functions

void setuplevelSelectMenu(void)
{
	setupBackground();
	loadLevels();
	loadHighestCompletedSave();
	selectedLevel = getLastPlayedLevel();
	if (selectedLevel >= getLevelsLen()) selectedLevel = getLevelsLen() - 1;
}

void levelSelectProcess(void)
{
	framesSinceSelectionChange += deltaTime;
	tickAnimation(&selectionChangeAnimation);

	processLevelSelectInput();

	int originX = -lerp(lastPosX, getLevel(selectedLevel)->x, selectionChangeAnimation.t);
	int originY = -lerp(lastPosY, getLevel(selectedLevel)->y, selectionChangeAnimation.t);

	if (justLaunched) {
		originX = 2000;
		originY = 2000;
	}

	drawBackground(originX / 20, originY / 20);

	if (justLaunched || (lastPosX == -2000 && lastPosY == -2000)) {
		drawStartTitle(originX, originY, selectionChangeAnimation.t >= 1.0 && !justLaunched);
	}

	// Print text over 20 frames after switching selection, with 3 frame delay
	// at the beginning
	float percentageTextVisible = (framesSinceSelectionChange - 3) / 20.0;
	if (framesSinceSelectionChange < 3) percentageTextVisible = 0.0;
	if (percentageTextVisible > 1.0) percentageTextVisible = 1.0;

	originX += LCD_COLUMNS / 2;
	originY += LCD_ROWS / 2;
	drawLevels(selectedLevel, originX, originY);
	drawLevelText(selectedLevel, percentageTextVisible, originX, originY);
}
