/* *****************************************************************************
*  games/retrotime/src/Common.h                                               *
*  --------------------------------------------------------------------------- *
*  Port of the original Common.h - shared game-state constants/enums (as       *
*  #define int constants - no `enum` keyword on this dialect) and the menu/    *
*  game description tables. `char*` fields (`name`/`description`/             *
*  `shortdescription`) became `int*` (strings are `int[]` on this platform).   *
*  Dropped the whole alpha cross-fade block (`MaxAlpha`/`AlphaIncrease`/       *
*  `MaxAlphaTime`/`AlphaEnabled`/`GameAlpha*`/`DrawTextColorBitmapCache*`) -    *
*  see CGame.c's own header comment for why: the real, already-shipped native  *
*  Vircon32 sibling of this exact game (`retrotime_vircon32`) already made     *
*  this same call (its own `CGame_StartFade` is a literal no-op, and          *
*  `CGame_StartCrossFade` just changes state immediately, no dithered-        *
*  pattern screenshot fade at all) - followed that precedent instead of       *
*  re-deriving a workaround for this shim's own pushContext+drawBitmap        *
*  limitation (see CGame.c). `DesiredFps`/`FPSScale` also dropped - this      *
*  port drives `playdate->display->setRefreshRate` directly with a literal.   *
*  Dropped the struct `typedef`s (bare tag works once defined, matches every  *
*  other port).                                                               *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef COMMON_H
    #define COMMON_H

#define debugInfoStats false
#define debugShowCollisionShapes false

#define epsilion 0.0001

#define ScreenWidth 400
#define ScreenHeight 240
#define xscale (ScreenWidth / 1280.0)
#define yscale (ScreenHeight / 720.0)

#define ScoreBarHeight (int)(39*yscale)

// this port drives playdate->display->setRefreshRate with this same literal
// (see main.c) - kept as real macros (not hand-multiplied away) since two of
// the bigger games (FastEddy, Frog) use FPSScale in a RUNTIME expression,
// not just inside other #defines, matching upstream exactly is simplest here
#define DesiredFps 30
#define FPSScale (60.0 / DesiredFps)

//GameStates
#define initDiff 50

#define GSIntro 1
#define GSGame 2
#define GSTitleScreen 3
#define GSRamIt 4
#define GSSubScore 5
#define GSSpaceInvaders 6
#define GSBreakout 7
#define GSFrog 8
#define GSSnake 9
#define GSPang 10
#define GSTetris 11
#define GSEddy 12

#define GSIntroInit GSIntro + initDiff
#define GSGameInit GSGame + initDiff
#define GSTitleScreenInit GSTitleScreen + initDiff
#define GSRamItInit GSRamIt + initDiff
#define GSSubScoreInit GSSubScore + initDiff

#define GSSpaceInvadersInit GSSpaceInvaders + initDiff
#define GSBreakoutInit GSBreakout + initDiff
#define GSFrogInit GSFrog + initDiff
#define GSSnakeInit GSSnake + initDiff
#define GSPangInit GSPang + initDiff
#define GSTetrisInit GSTetris + initDiff
#define GSEddyInit GSEddy + initDiff

//SubGameStates
#define SGNone 0
#define SGReadyGo 1
#define SGGame 2
#define SGTimeUp 3
#define SGFrame 4
#define SGCalcScore 5
#define SGFadeIn 6
#define SGPauseMenu 7
#define SGGameHelp 8

//GameModes
#define Modes 3
#define GMRetroCarousel 0
#define GMGame 1
#define GMTimeAttack 2

#define Games 8

//PAUSEMENUS
#define PMNone -1
#define PMContinue 0
#define PMQuit 1
#define PMMusicVol 2
#define PMSoundVol 3
#define PMGameHelp 4

#define PauseMenus 10

//main menus
#define MMStart 0
#define MMHighScores 1
#define MMHelp 2
#define MMOptions 3
#define MMCredits 4
//Sub Main Menus
#define MMSelectGameMode 5
#define MMSelectGame 6
//6 because only fist 5 are real main menu
#define MainMenus 5

//options menu
#define OMMusicVol 0
#define OMSoundVol 1
#define OMResetHighScores 2
#define OMBack 3
#define OptionMenus 4

struct ModeDesc {
	int mode;
	int* name;
	int* description;
};

struct GameDesc {
	int state;
	int* name;
	int* description;
	int* shortdescription;
};

struct PauseMenuDesc {
	int menu;
	int* name;
};

struct GPGamePauseMenusDesc {
	int game;
	int[5] menus;
};

struct MainMenusDesc {
	int menu;
	int* name;
};

struct OptionMenusDesc {
	int menu;
	int* name;
};

extern int FrameTime, Frames;
extern float CurrentMs;

// real LCDPattern (this shim added real support for the "cast an LCDPattern
// to LCDColor" idiom - see games/pdxlander's own port notes) replacing
// upstream's `0b10101010`-style binary literals (not supported on this
// dialect) with the hex equivalent - used for Snakey's head tile and Block
// Stacker's ghost-piece dimming.
extern int[16] kColorGrey;

extern GameDesc[Games] GSGames;
extern ModeDesc[Modes] GMModes;
extern MainMenusDesc[MainMenus] MMMainMenus;
extern OptionMenusDesc[OptionMenus] OMOptionMenus;
extern GPGamePauseMenusDesc[Games] GPGamePauseMenus;
extern PauseMenuDesc[PauseMenus] PMPauseMenus;

// small helper (matches the real upstream `faststrcat` used pervasively for
// manual string building, since this dialect has no formatString/sprintf -
// see pd_helperfuncs.h's own header comment)
int* faststrcat( int* dest, int* src );
// convenience wrapper (matches games/sokoban's own GameFuncs.c helper) for
// the extremely common "append an int as decimal text" case - saves a
// separate itoa()-into-a-temp-buffer-then-faststrcat() dance at every score/
// HUD/menu text call site across all 8 games
int* appendInt( int* dest, int value );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
