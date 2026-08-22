/* *****************************************************************************
*  games/znax/src/common.h                                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original common.h. Dropped `#include <inttypes.h>`/            *
*  `#include "cworldparts.h"`/`"cselector.h"`/`"cgametypemenu.h"`/            *
*  `"cmainmenu.h"` in favor of forward declares + amalgamation ordering       *
*  (matches this project's established convention - see e.g.                  *
*  games/rubido/src/commonvars.h's own header comment for why per-file        *
*  cross-includes were dropped project-wide). Split every POINTER multi-      *
*  declarator (`LCDBitmap *IMG_timeover, *IMG_highscores, ...;`) into one     *
*  `extern LCDBitmap* Name;` line each - confirmed by probe during the        *
*  rubido port that a pointer multi-declarator fails outright on this        *
*  dialect ("expected identifier"), unlike a plain multi-declarator (like     *
*  `PDButtons currButtons, prevButtons;` below, needing no change at all).    *
*  `uint32_t`/`long int` -> `int` (no fixed-width or `long` integer types on   *
*  this platform).                                                           *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef COMMON_H
    #define COMMON_H

struct CWorldParts;
struct CSelector;
struct CGameTypeMenu;
struct CMainMenu;

extern LCDBitmap* IMG_timeover;
extern LCDBitmap* IMG_highscores;
extern LCDBitmap* IMG_background;
extern LCDBitmap* IMG_ready;
extern LCDBitmap* IMG_go;
extern LCDBitmap* IMG_intro1;
extern LCDBitmap* IMG_intro2;
extern LCDBitmap* IMG_titlescreen;
extern LCDBitmap* IMG_credits;
extern LCDBitmap* IMG_cursor;
extern LCDBitmap* IMG_play1;
extern LCDBitmap* IMG_play2;
extern LCDBitmap* IMG_highscores1;
extern LCDBitmap* IMG_highscores2;
extern LCDBitmap* IMG_credits1;
extern LCDBitmap* IMG_credits2;
extern LCDBitmap* IMG_selectgametype;
extern LCDBitmap* IMG_fixedtimer1;
extern LCDBitmap* IMG_fixedtimer2;
extern LCDBitmap* IMG_relativetimer1;
extern LCDBitmap* IMG_relativetimer2;
extern LCDBitmapTable* IMG_blocks;
extern LCDFont* font;
extern PDMenuItem* menu1;
extern PDMenuItem* menu2;
extern PDMenuItem* menu3;
extern bool GlobalSoundEnabled;
extern int Timer, AddToScore;
extern int GameState;
extern int Score;
extern int GameType;
extern SaveData saveData;
extern CSelector* Selector;
extern CGameTypeMenu* MenuGameType;
extern int Time;
extern int ScoreTimer;
extern int Counter;
extern CMainMenu* MainMenu;
extern PDButtons currButtons, prevButtons;
extern int movesLeft;

void registerZnaxAssets( void );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
