/* *****************************************************************************
*  games/sokoban/src/Common.h                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original Common.h. Dropped LevelEditorMode/LevelHasChanged/     *
*  StageReload/InstalledLevelPacks[][]/GetString/AskingGetString/              *
*  MaxLenGetString/NormalCreateName/WINDOW_WIDTH/HEIGHT (unused duplicate of   *
*  ORIG_WINDOW_*), and `char *LevelPackName`/`char *FileName` (dynamic         *
*  runtime file-path building - no longer needed at all) - all level-editor    *
*  state, cut along with the level editor itself (see README.md's "Scope:      *
*  the level editor" section - this platform has no filesystem to support      *
*  it: no way to save an edited level, no way for a player to side-load a      *
*  file onto the console at all). **Level packs themselves are NOT cut** -     *
*  all 18 real, unmodified upstream packs are baked into the ROM at build      *
*  time (leveldata.h) and browsable exactly like upstream's own multi-pack UI  *
*  (Titlescreen.c) - `SelectedLevelPack` is back as an index into              *
*  leveldata.h's `LevelPackTexts`/`LevelPackDisplayNames` arrays (an `int`,    *
*  not upstream's dynamic `char[]` name - there's a fixed, known set of packs  *
*  now, no runtime scanning). `UnlockedLevelsPerPack` (NOT part of upstream -  *
*  upstream persisted one unlock-progress file PER pack, by name; this        *
*  platform's memory card only has `PD_FILE_MAX_NAMED_FILES` (8) named-file    *
*  slots, nowhere near enough for 18 packs, so all of them share ONE file as   *
*  a single fixed-size array instead, see GameFuncs.c's own header comment).   *
*  Split the POINTER multi-declarator (`LCDBitmap *IMGBackground,*IMGFloor,   *
*  ...;`) into one `extern LCDBitmap* Name;` line each - confirmed since the   *
*  rubido port that this dialect rejects a pointer multi-declarator outright.  *
***************************************************************************** */

// *****************************************************************************
    // start include guard
    #ifndef COMMON_H
    #define COMMON_H

struct CWorldParts;
struct CLevelPackFile;

extern LCDBitmap* IMGBackground;
extern LCDBitmap* IMGFloor;
extern LCDBitmap* IMGPlayer;
extern LCDBitmap* IMGBox;
extern LCDBitmap* IMGSpot;
extern LCDBitmap* IMGEmpty;
extern LCDBitmap* IMGWall;
extern LCDBitmap* IMGTitleScreen;
extern LCDBitmapTable* IMGPlayerTable;
extern LCDBitmapTable* IMGBoxTable;
extern LCDFont* font;
extern LCDFont* BigFont;
extern LCDFont* RobotoMedium;
extern int GameState;
extern int Selection;
extern int InstalledLevels;
extern int SelectedLevel;
extern int SelectedLevelPack;
extern int UnlockedLevels;
extern int[NUMLEVELPACKS] UnlockedLevelsPerPack;
extern CWorldParts* WorldParts;
extern CLevelPackFile* LevelPackFile;
extern int AskingQuestionID;
extern bool AskingQuestion;
extern bool showFPS;
extern bool paused;
extern PDButtons currButtons, prevButtons;
extern int framecount, frameUpStart, frameDownStart, frameLeftStart, frameRightStart, frameAStart;

// NOT part of upstream - the bake-time asset bridge, see vircon_assets.c
void registerSokobanAssets( void );

// *****************************************************************************
    // end include guard
    #endif
// *****************************************************************************
