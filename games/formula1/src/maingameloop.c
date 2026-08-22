/* *****************************************************************************
*  games/formula1/src/maingameloop.c                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original maingameloop.c. Dialect changes:                      *
*   - `#include <stdlib.h>`/`<stdio.h>` dropped.                              *
*   - `const char* path` -> `int* path` in `loadImageAtPath`/                 *
*     `loadBitmapTableAtPath`.                                                *
*   - `pd->system->error("Error loading image at path '%s': %s", path,       *
*     outErr)` (variadic, doesn't exist here) -> a fixed string plus a        *
*     separate `logToConsole(outErr)` call with the real dynamic error text,  *
*     same pattern `games/rubido/src/pd_helperfuncs.c`'s `loadImageAtPath`    *
*     already established for the identical upstream idiom.                  *
*   - `pd->system->addMenuItem(..., MenuItemCallback, ...)` -> `&MenuItemCallback`*
*     (function pointers need an explicit `&` on this platform).             *
*   - `pd->system->setUpdateCallback(mainLoop, NULL)` (in src/main.c, not     *
*     here) needs the same `&mainLoop` treatment.                             *
*   - `resetGlobals()`/`setupGame()`/`terminateGame()`/`mainLoop()` bodies    *
*     are otherwise byte-for-byte upstream.                                   *
***************************************************************************** */
#include "pd_api.h"
#include "crank.h"
#include "maingameloop.h"
#include "commonvars.h"
#include "intro.h"
#include "sound.h"
#include "game.h"
#include "savestate.h"

LCDBitmap* loadImageAtPath(int* path)
{
    int* outErr = NULL;
    LCDBitmap* img = pd->graphics->loadBitmap(path, &outErr);
    if (outErr != NULL) {
        pd->system->error("Error loading image!");
        pd->system->logToConsole(outErr);
    }
    return img;
}

LCDBitmapTable* loadBitmapTableAtPath(int* path)
{
    int* outErr = NULL;
    LCDBitmapTable* table = pd->graphics->loadBitmapTable(path, &outErr);
    if (outErr != NULL) {
        pd->system->error("Error loading image table!");
        pd->system->logToConsole(outErr);
    }
    return table;
}

void preloadImages(void)
{
    introFont = loadBitmapTableAtPath("images/bigfont");
    lcdFont = loadBitmapTableAtPath("images/lcdfont");
    Player = loadImageAtPath("images/player");
    Enemy = loadImageAtPath("images/enemy");
    Background = loadImageAtPath("images/background");
}

void unLoadImages(void)
{
	pd->graphics->freeBitmapTable(introFont);
	pd->graphics->freeBitmapTable(lcdFont);
	pd->graphics->freeBitmap(Player);
	pd->graphics->freeBitmap(Enemy);
	pd->graphics->freeBitmap(Background);
}

void MenuItemCallback(void* userdata)
{
    setHiScore(0);
}

void resetGlobals(void)
{
	frames = 0;
	for (int X = 0; X < 3; X++)
		for (int Y = 0; Y < 3; Y++)
			EnemyStates[X][Y] = false;
	for (int X = 0; X < 3; X++)
		PlayerStates[X] = false;
	PlayerStates[1] = false;
}

// game initialization
void setupGame(void)
{
    resetGlobals();
	pd->graphics->setBackgroundColor(kColorBlack);
	gameState = gsInitIntro;
    setCrankMoveThreshold(70.0);
    preloadImages();
    initSaveState();
    initSound();
    setSoundOn(1);
    resetHiScoreMenuItem = pd->system->addMenuItem("Reset HiScore", &MenuItemCallback, NULL);
}

void terminateGame(void)
{
	unLoadImages();
	deinitSound();
	pd->system->removeAllMenuItems();
}

// main update function
int mainLoop(void* ud)
{
    int result = 1;
    prevButtons = currButtons;
    pd->system->getButtonState(&currButtons, NULL, NULL);

    //gamestate handling
    switch (gameState)
    {
        case gsInitIntro:
        case gsIntro:
            intro();
            break;
        case gsInitGame:
        case gsGame:
            game();
            break;
        case gsInitGameIntro:
        case gsGameIntro:
            gameIntro();
            break;
        case gsInitGameOver:
        case gsGameOver:
            gameOver();
            break;
        default:
            break;
    }
    if (debugMode)
    {
        pd->system->drawFPS(0, 0);
    }
	return result;
}
