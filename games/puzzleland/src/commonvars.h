/* *****************************************************************************
*  games/puzzleland/src/commonvars.h                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original commonvars.h. Dialect changes from upstream:          *
*   - `#include <pd_api.h>`/`<stdbool.h>` (angle brackets) dropped - not      *
*     needed; this project's `pd_api.h` is reached via the amalgamation's own  *
*     include order (see main.c), matching every other port in this project.  *
*   - `typedef struct CHand CHand;`/`typedef struct CFairy CFairy;`-style     *
*     opaque forward declares in chand.h/cfairy.h themselves already avoided   *
*     this (bare `struct X;`, see those files) - this header only ever needs   *
*     POINTER-to-CHand/CFairy, so it forward-declares them directly rather      *
*     than #including the full headers (matches games/rubido's own            *
*     commonvars.h convention, avoids upstream's circular #include risk).      *
*   - `extern const char* const LevelPasswords[36];` -> `extern int*[36]      *
*     LevelPasswords;` (`const char*` -> `int*`, array-of-pointers is          *
*     `Type*[N] name`, dropped the outer `const` - assigning a `const`-        *
*     qualified value into a non-const target is rejected on this dialect,     *
*     and nothing here ever mutates the array anyway).                        *
*   - `extern const char Letters[4][7];` -> `extern int[4][7] Letters;`        *
*     (`char` -> `int`, array declarator order).                              *
*   - `extern LCDBitmap *BorderImages[BorderCount];` (POINTER multi-           *
*     declarator via array) -> `extern LCDBitmap*[BorderCount] BorderImages;`  *
*   - `unsigned int` -> `int` throughout (StartTime/EndTime/prevLogTime/       *
*     FrameTime/Frames); `uint32_t OldTime` -> `int OldTime` (confirmed        *
*     genuinely dead - only ever reset to 0, never read - kept for fidelity).  *
*   - `Screen`/`font` (LCDBitmap* / LCDFont* externs with ZERO uses anywhere  *
*     upstream, not even freed) were dropped entirely - confirmed by grep      *
*     across the whole original src tree, nothing references either one.      *
*     `Text`/`PrevLevel`/`NextLevel` ARE at least touched (freed in            *
*     nextstage.c's DeInit functions, never actually assigned real content)    *
*     so those were kept for fidelity - `freeBitmap(NULL)` is a documented    *
*     safe no-op on this shim.                                                *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef COMMONVARS_H
    #define COMMONVARS_H

struct CHand;
struct CFairy;

    #define WINDOW_WIDTH 320
    #define WINDOW_HEIGHT 240
    #define FRAMERATE 30

    #define ShowFpsDefault false
    #define BatteryMonitoring false

    #define GSTitleScreen 1
    #define GSOldManSpeaking 2
    #define GSPasswordEntry 3
    #define GSOptions 4
    #define GSCredits 5
    #define GSIntro 6
    #define GSQuit 7
    #define GSGame 8
    #define GSStageClear 9
    #define GSNextStage 10
    #define GSStageSelect 11

    #define GSInitDiff 50

    #define GSTitleScreenInit (GSTitleScreen + GSInitDiff)
    #define GSOldManSpeakingInit (GSOldManSpeaking + GSInitDiff)
    #define GSPasswordEntryInit (GSPasswordEntry + GSInitDiff)
    #define GSOptionsInit (GSOptions + GSInitDiff)
    #define GSCreditsInit (GSCredits + GSInitDiff)
    #define GSIntroInit (GSIntro + GSInitDiff)
    #define GSGameInit (GSGame + GSInitDiff)
    #define GSStageClearInit (GSStageClear + GSInitDiff)
    #define GSNextStageInit (GSNextStage + GSInitDiff)
    #define GSStageSelectInit (GSStageSelect + GSInitDiff)

    #define BlockCount 13
    #define BorderCount 7
    #define BlockWidth 12
    #define BlockHeight 12
    #define XOffsetGame 40
    #define YOffsetGame 34
    #define XOffsetPassword 50
    #define YOffsetPassword 75
    #define XOffsetStageSelect 50
    #define YOffsetStageSelect 40
    #define Cols 20
    #define Rows 16
    #define MinPlayAreaX XOffsetGame
    #define MinPlayAreaY YOffsetGame
    #define MaxPlayAreaX (XOffsetGame + BlockWidth * Cols)
    #define MaxPlayAreaY (YOffsetGame + BlockHeight * Rows)
    #define LetterRows 4
    #define LetterCols 7

extern int*[36] LevelPasswords;
extern int[4][7] Letters;

// the whole 36-level board layout, baked into ROM at build time (no
// filesystem on this platform - see CLAUDE.md point 3 and this port's own
// README "Level data" section) - reuses the exact same, already-verified
// binary (byte-for-byte spot-checked against upstream's level1.lev) from the
// sibling native Vircon32 port, C:\github\puzzleland_vircon32
embedded int[Cols * Rows * 36] Levels = "assets\\levels\\levels.dat";

//common stuff
extern LCDBitmap* Background;
extern LCDBitmap* Text;
extern CFairy* Fairy;
extern LCDFont* Nano;
extern LCDFont* Mini;
extern LCDFont* Mini2X;
extern LCDFont* Ash;

//Game Stuff
extern int GameState;
extern int Level;
extern CHand* Hand;
extern int StartTime;
extern int EndTime;
extern int OldTime;
extern int GameMoveCoolDown, PasswordEntryCoolDown;
extern PDMenuItem* menuItem1;
extern PDMenuItem* menuItem2;
extern PDMenuItem* menuItem3;
extern bool NeedGameReset;

//Puzzle Game Stuff
extern LCDBitmap* BlockImage;
extern LCDBitmap* BlockActiveImage;
extern LCDBitmap*[BorderCount] BorderImages;
extern int[2][Cols][Rows] PlayField;
extern bool BlockActive;

//stage Clear Stuff
extern LCDBitmap* RoomBackground;
extern LCDBitmap* StageClearKader;

//Next Stage Stuff
extern LCDBitmap* Bridge;
extern LCDBitmapTable* BridgeFrames;
extern LCDBitmap* PrevLevel;
extern LCDBitmap* NextLevel;

extern PlaydateAPI* pd;
extern PDButtons currButtons, prevButtons;
extern int showFps;
extern int prevLogTime;
extern int FrameTime, Frames;
extern float CurrentMs;

void setPDPtr(PlaydateAPI* p);
void registerPuzzlelandAssets(void);

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
