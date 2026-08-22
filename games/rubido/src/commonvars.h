/* *****************************************************************************
*  games/rubido/src/commonvars.h                                              *
*  --------------------------------------------------------------------------- *
*  Port of the original commonvars.h. Dialect changes from upstream:          *
*   - `#include <pd_api.h>` (angle brackets) -> `#include "pd_api.h"`.        *
*     Dropped `<stdbool.h>` (unused beyond what's already available).         *
*   - `typedef struct CBoardParts CBoardParts;` (the standard ANSI-C          *
*     opaque-forward-declare-with-typedef idiom, used 4 times here) fails     *
*     outright on this dialect - confirmed by a standalone probe before       *
*     touching this file: `struct Name` at a USE site (which is exactly what  *
*     the right-hand side of that typedef is) is illegal                      *
*     (VIRCON32_C_DIALECT.md's "struct is a definition-only keyword" rule).   *
*     Replaced with a bare forward declare, `struct CBoardParts;` (no         *
*     typedef needed at all - the bare tag becomes directly usable as a type  *
*     the moment it's declared, whether or not a body has been given yet).    *
*     Confirmed by a second probe that repeating the SAME bare forward        *
*     declare across several separately-#include-guarded headers (this       *
*     project's convention throughout every file that needs the same         *
*     opaque type) is a harmless no-op, even after the type's real            *
*     definition has already been seen elsewhere - so no cross-file          *
*     deduplication effort was needed converting this whole codebase.         *
*   - `extern LCDBitmap *IMGCredits,*IMGPeg,...;` / `extern PDMenuItem*       *
*     menuItem1, *menuItem2, *menuItem3;` (POINTER multi-declarators, `Type*  *
*     a, *b;`) -> one `extern Type* name;` line each. Confirmed by probe:     *
*     unlike a plain (non-pointer) multi-declarator line, which this dialect  *
*     handles fine (`PDButtons prevButtons, currButtons;` below needed no     *
*     change), a POINTER multi-declarator fails ("expected identifier").      *
*   - `unsigned int` -> `int` (no unsigned types in this dialect at all).     *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef COMMONVARS_H
    #define COMMONVARS_H

// forward declares only (no #include "cselector.h"/"cmainmenu.h" here) -
// this file only ever needs POINTER-to-these types below, which doesn't
// need the full struct body, and avoids upstream's own circular #include
// (cselector.h itself #includes commonvars.h) entirely - matches this
// project's established convention (see e.g. games/worm's own
// Worm.h/SaveData.h) of controlling real cross-file ordering through the
// top-level amalgamation main.c instead of relying on per-file #includes
struct CBoardParts;
struct CPeg;
struct SPoint;
struct CSelector;
struct CMainMenu;

    #define FRAMERATE 15

    // The diffrent difficultys
    #define VeryEasy 0
    #define Easy 1
    #define Hard 2
    #define VeryHard 3

    // The diffrent gameStates possible in the game
    #define GSQuit 0
    #define GSGame 1
    #define GSTitleScreen 2
    #define GSDifficultySelect 3
    #define GSCredits 4

    #define GSInitDiff 50

    #define GSGameInit (GSGame + GSInitDiff)
    #define GSTitleScreenInit (GSTitleScreen + GSInitDiff)
    #define GSDifficultySelectInit (GSDifficultySelect + GSInitDiff)
    #define GSCreditsInit (GSCredits + GSInitDiff)

    // window size
    #define WINDOW_WIDTH 320
    #define WINDOW_HEIGHT 240

    //game defines
    #define NrOfRows 9
    #define NrOfCols 9
    #define TileWidth 24
    #define TileHeight 24
    #define IDPeg 1
    #define XOffSet 10
    #define YOffSet 11

extern LCDBitmap* IMGCredits;
// LCDBitmapTable, not LCDBitmap - see src/cpeg.c's own header comment for
// why (this shim's drawBitmap doesn't clip a ROM-texture draw to a sub-
// region at all, only bounding-box accept/reject - so upstream's
// DrawBitmapSrcRec crop-from-a-strip trick can't work for this asset;
// registered as a real bitmap TABLE of 7 already-cropped frames instead)
extern LCDBitmapTable* IMGPeg;
extern LCDBitmap* IMGBackground;
extern LCDBitmap* IMGVeryEasy1;
extern LCDBitmap* IMGEasy1;
extern LCDBitmap* IMGHard1;
extern LCDBitmap* IMGVeryHard1;
extern LCDBitmap* IMGEasyInfo;
extern LCDBitmap* IMGVeryEasyInfo;
extern LCDBitmap* IMGHardInfo;
extern LCDBitmap* IMGVeryHardInfo;

//game
extern CSelector* GameSelector;
extern bool PrintFormShown;
extern int Moves;
extern int[4] BestPegsLeft; // array that holds the best amount of pegs left for each difficulty
extern int Difficulty;
extern CBoardParts* BoardParts; // boardparts instance that will hold all the boardparts

//titlescreen
extern CMainMenu* Menu;

//main
extern PDButtons prevButtons, currButtons;
extern int showFps;
extern int prevLogTime;
extern int FrameTime, Frames;
extern float CurrentMs;
extern bool BatteryMonitoring;
extern PlaydateAPI* pd;
extern PDMenuItem* menuItem1;
extern PDMenuItem* menuItem2;
extern PDMenuItem* menuItem3;
extern int GameState; // the game state
extern LCDFont* Ash;

void setPDPtr( PlaydateAPI* p );
void registerRubidoAssets( void );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
