/* *****************************************************************************
*  games/deathstarshooter/src/main.c                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original main.c (the real Playdate `eventHandler`/`initGame`/   *
*  `update`). Real, unmodified game state machine - every change here is       *
*  pure dialect syntax or a fixed-arity replacement for a variadic call this   *
*  dialect doesn't have:                                                       *
*   - `uint32_t arg` -> `int arg` (no stdint.h on this platform).             *
*   - Dropped the `#ifdef _WINDLL __declspec(dllexport) #endif` block (dead   *
*     code here - `_WINDLL` is never defined on this platform, no DLL-export   *
*     ABI concept at all - matches every other port in this project) and the  *
*     `(void)arg;` no-op cast statement (nothing to silence a warning about    *
*     here; harmless to drop).                                                *
*   - `pd->system->error("%s:%i Couldn't load font %s: %s", __FILE__,          *
*     __LINE__, fontpath, err);` -> a single pre-built string via              *
*     strcpy/strcat (no varargs, and `__FILE__`/`__LINE__` don't exist on      *
*     this platform at all - VIRCON32_C_DIALECT.md #8).                       *
*   - `const char*` -> `int*`; `struct gameInfo` -> `GameInfo` (see game.h's   *
*     own header comment for the rename reasoning).                          *
*   - Added one call not in upstream: `registerDeathStarShooterAssets()` (NOT *
*     part of the real PlaydateAPI - see vircon_assets.c) MUST run before the  *
*     `loadFont()`/`loadAllBitmaps()` calls just below it, since those        *
*     resolve their path strings against the table this call populates.      *
*                                                                              *
*  STATUS_CRANK_DOCKED scope note (see this game's own README for the full    *
*  writeup): this shim's simulated crank (shim/pd_impl_sys_extra.h) never     *
*  reports docked (`isCrankDocked()` always returns false/0 - there is no     *
*  physical crank on this platform to dock in the first place) - so           *
*  `update()`'s own `if(isCrankDocked(pd)) gameInfo.gamestate =                *
*  STATUS_CRANK_DOCKED;` check (kept exactly as upstream wrote it) simply     *
*  never fires. STATUS_CRANK_DOCKED and drawCrankOutScreen() stay fully wired  *
*  and reachable in principle (this is not a case of a state becoming a       *
*  permanent trap - quite the opposite, it becomes permanently UNREACHABLE,    *
*  which leaves nothing stuck) - matches every other crank-using port in this  *
*  project (games/formula1, games/spaceshipment) treating the simulated crank *
*  as always-undocked/always-usable.                                         *
***************************************************************************** */

int update(void* userdata);
int* fontpath = "fonts/Asheville-Sans-14-Bold.pft";
int* bigfontPath = "fonts/Nontendo-Bold-2x.pft";
LCDFont* font = NULL;
LCDFont* bigFont = NULL;

GameInfo gameInfo;

int eventHandler(PlaydateAPI* pd, PDSystemEvent event, int arg)
{

	if ( event == kEventInit ) {
        // bake-time asset bridge (NOT part of upstream) - must run before
        // the loadFont()/loadAllBitmaps() calls just below, see
        // vircon_assets.c's own header comment
        registerDeathStarShooterAssets();

        int* err = NULL;
        font = pd->graphics->loadFont(fontpath, &err);
        bigFont = pd->graphics->loadFont(bigfontPath, &err);

        if (font == NULL) {
            int[128] msg;
            strcpy(msg, "Couldn't load font ");
            strcat(msg, fontpath);
            strcat(msg, ": ");
            if (err != NULL) strcat(msg, err);
            pd->system->error(msg);
        }

        if (bigFont == NULL) {
            int[128] msg;
            strcpy(msg, "Couldn't load font ");
            strcat(msg, bigfontPath);
            strcat(msg, ": ");
            if (err != NULL) strcat(msg, err);
            pd->system->error(msg);
        }

        // Load bitmaps
        loadAllBitmaps(pd);

        // Init game state
        gameInfo.gamestate = STATUS_INIT_START_SCREEN;

		// Note: If you set an update callback in the kEventInit handler, the system assumes the game is pure C and doesn't run any Lua code in the game
		pd->system->setUpdateCallback(&update, pd);
	}

	return 0;
}


// Method to init a new game
void initGame(PlaydateAPI* pd) {
    // Score to 0
    gameInfo.score = 0;

    // Reset timers
    pd->system->resetElapsedTime();
    gameInfo.timer = INIT_TIMER;

    // Init dir to be sure it was init
    gameInfo.playerDir = 0.0;

    // Reset shootList
    for(int i = 0; i < SHOOT_MAX; i++) {
        gameInfo.shoots[i].x = 0;
        gameInfo.shoots[i].y = 0;
        gameInfo.shoots[i].dir = 0;
        gameInfo.shoots[i].active = 0;
    }

}

int update(void* userdata)
{
	PlaydateAPI* pd = userdata;

    if(isCrankDocked(pd)) {
        gameInfo.gamestate = STATUS_CRANK_DOCKED;
    }

    // Process depending on Gameinfo
    switch (gameInfo.gamestate) {
        case STATUS_INIT_START_SCREEN :
            // display home screen
            pd->graphics->clear(kColorWhite);
            drawWelcomeScreen(pd);
            gameInfo.gamestate = STATUS_START_SCREEN;

            break;
        case STATUS_START_SCREEN :
            if(anyButtonPressed(pd) == 1) {
                gameInfo.gamestate = STATUS_INIT_GAME;
            }
            break;
        case STATUS_INIT_GAME :
            initGame(pd);
            gameInfo.gamestate = STATUS_PLAY_GAME;
            break;
        case STATUS_PLAY_GAME :
            // Read Crank info and update
            gameInfo.playerDir = readDirection(pd);

            // Read shoot button and add a shoot
            if(anyButtonPressed(pd) == 1) {
                addShoot(&gameInfo);
            }

            // Move the others elements of the game
            updateBoard(pd, &gameInfo);

            // Draw game screen elements
            drawGameScreen(pd, &gameInfo, font, bigFont);

            break;
        case STATUS_GAME_OVER_STARTING :
            drawGameOverScreen(pd, &gameInfo, font);
            gameInfo.gamestate = STATUS_GAME_OVER;
            pd->system->resetElapsedTime();
        case STATUS_GAME_OVER :
            // display lost screen and go Home if any button pressed
            if(anyButtonPressed(pd) == 1 && pd->system->getElapsedTime() > 2) {
                gameInfo.gamestate = STATUS_INIT_GAME;
            }
            break;
        case STATUS_CRANK_DOCKED :
            drawCrankOutScreen(pd);
            // When crank is undocked, return to game start
            if(!isCrankDocked(pd)) {
              gameInfo.gamestate = STATUS_INIT_START_SCREEN;
            }
            break;
        default:
            // If we arrive in default, there was a big issue, go back to start screen (and re-init graphics)
            gameInfo.gamestate = STATUS_INIT_START_SCREEN;
    }

	return 1;
}
