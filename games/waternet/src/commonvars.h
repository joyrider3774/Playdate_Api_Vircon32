#ifndef commonvars_h
#define commonvars_h

#include "pd_api.h"

#define tileSize 24

#define maxBoardWidth 10
#define maxBoardHeight 8

#define maxBoardBgWidth 10
#define maxBoardBgHeight 8

#define maxBoardSize 80

#define gsGame 0
#define gsTitle 1
#define gsLevelSelect 2
#define gsLevelsCleared 3
#define gsHelpRotate 4
#define gsHelpRotate2 5
#define gsHelpRotate3 6
#define gsHelpRotateSlide 7
#define gsHelpRotateSlide2 8
#define gsHelpRotateSlide3 9
#define gsHelpRotateSlide4 10
#define gsHelpSlide 11
#define gsHelpSlide2 12
#define gsHelpSlide3 13
#define gsIntro 14

#define gsInitDiff 50

#define gsInitGame (gsInitDiff + gsGame)
#define gsInitTitle (gsInitDiff + gsTitle)
#define gsInitLevelSelect (gsInitDiff + gsLevelSelect)
#define gsInitLevelsCleared (gsInitDiff + gsLevelsCleared)
#define gsInitHelpRotate (gsInitDiff + gsHelpRotate)
#define gsInitHelpRotate2 (gsInitDiff + gsHelpRotate2)
#define gsInitHelpRotate3 (gsInitDiff + gsHelpRotate3)
#define gsInitHelpRotateSlide (gsInitDiff + gsHelpRotateSlide)
#define gsInitHelpRotateSlide2 (gsInitDiff + gsHelpRotateSlide2)
#define gsInitHelpRotateSlide3 (gsInitDiff + gsHelpRotateSlide3)
#define gsInitHelpRotateSlide4 (gsInitDiff + gsHelpRotateSlide4)
#define gsInitHelpSlide (gsInitDiff + gsHelpSlide)
#define gsInitHelpSlide2 (gsInitDiff + gsHelpSlide2)
#define gsInitHelpSlide3 (gsInitDiff + gsHelpSlide3)
#define gsInitIntro (gsInitDiff + gsIntro)

#define diffVeryEasy 0
#define diffEasy 1
#define diffNormal 2
#define diffHard 3
#define diffVeryHard 4
#define diffRandom 5
#define diffCount 6

#define gmRotate 0
#define gmSlide 1
#define gmRotateSlide 2
#define gmCount 3

#define mmStartGame 0
#define mmHelp 1
#define mmOptions 2
#define mmCredits 3
#define mmCount 4

#define opMusic 0
#define opSound 1
#define opSkin 2
#define opInverted 3
#define opCount 4

#define tsMainMenu 0
#define tsGameMode 1
#define tsDifficulty 2
#define tsOptions 3
#define tsCredits 4

#define levelCount 25
#define arrowDown 122
#define arrowUp 120
#define arrowLeft 123
#define arrowRight 121
#define leftMenu 118
#define emptyFloor 49

#define maxSkins 24

#define FRAMERATE 15

// NOTE (Vircon32 port): every multi-declarator `extern type a, *b, *c;` line
// from upstream was split into one declaration per line - this dialect's
// declarator-list parser doesn't accept a repeated `*` after the first name
// in a comma list (confirmed via the real compiler, not a guess). Purely a
// syntax change; the actual variable set is identical to upstream, including
// de-duplicating upstream's own `blockTiles8` triple-declaration typo (a
// harmless no-op redeclaration in real C, but only one is kept here since a
// split-out form can't repeat it without a redefinition error).
extern int startPos;
extern int menuPos;
extern int maxLevel;
extern int selectedLevel;
extern int boardX;
extern int boardY;
extern int difficulty;
extern int gameState;
extern int boardWidth;
extern int boardHeight;
extern int boardSize;
extern int levelDone;
extern int titleStep;
extern int gameMode;
extern int posAdd;
extern int mainMenu;
extern int option;
extern int debugMode;
extern int needRedraw;
extern int paused;
extern int levelDoneBit;
extern int fpsStep;

extern PDMenuItem* SkinOptionMenuItem;
extern PDMenuItem* InvertedColorsOptionMenuItem;
extern PDMenuItem* musicOptionMenuItem;

extern int selectionX;
extern int selectionY;
extern int moves;
extern int randomSeedGame;
extern char[maxBoardSize] level;
extern PlaydateAPI* pd;
extern PDButtons currButtons;
extern PDButtons prevButtons;
extern LCDBitmap* titlescreenMap;
extern LCDBitmap* congratsMap;
extern LCDBitmapTable* blockTiles;
extern LCDBitmapTable* blockTiles2;
extern LCDBitmapTable* blockTiles3;
extern LCDBitmapTable* blockTiles4;
extern LCDBitmapTable* blockTiles5;
extern LCDBitmapTable* blockTiles6;
extern LCDBitmapTable* blockTiles7;
extern LCDBitmapTable* blockTiles8;
extern LCDBitmapTable* blockTiles9;
extern LCDBitmapTable* blockTiles10;
extern LCDBitmapTable* blockTiles11;
extern LCDBitmapTable* blockTiles12;
extern LCDBitmapTable* blockTiles13;
extern LCDBitmapTable* blockTiles14;
extern LCDBitmapTable* blockTiles15;
extern LCDBitmapTable* blockTiles16;
extern LCDBitmapTable* blockTiles17;
extern LCDBitmapTable* blockTiles18;
extern LCDBitmapTable* blockTiles19;
extern LCDBitmapTable* blockTiles20;
extern LCDBitmapTable* blockTiles21;
extern LCDBitmapTable* blockTiles22;
extern LCDBitmapTable* blockTiles23;
extern LCDBitmapTable* blockTiles24;
extern LCDBitmapTable* selectorTiles;
extern LCDBitmapTable* congratsScreenTiles;

void setPDPtr(PlaydateAPI* p);

#endif
