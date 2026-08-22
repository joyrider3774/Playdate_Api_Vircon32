/* *****************************************************************************
*  games/blips/src/Common.h                                                   *
*  --------------------------------------------------------------------------- *
*  Port of the original Common.h. Dropped `GetStringId/X/Y`/`AskingGetString`/  *
*  `MaxLenGetString`/`LevelEditorMode`/`LevelHasChanged`/`StageReload`/         *
*  `LevelPackName`/`LevelPackFileName`/`InstalledLevelPacks[][]`/               *
*  `InstalledLevelPacksCount`/`NormalCreateName`/`WINDOW_WIDTH`/`WINDOW_HEIGHT` *
*  (unused duplicate of `ORIG_WINDOW_*`) - all level-editor / dynamic-runtime- *
*  pack-scanning state, cut along with the level editor itself (see            *
*  README.md's "Scope: the level editor is cut" section - this platform has    *
*  no filesystem to support it at all: no way to save an edited level, no way  *
*  for a player to side-load a file onto the console in the first place).      *
*  **Level packs themselves are NOT cut** - all 4 real, unmodified upstream    *
*  packs (69 levels total) are baked into the ROM at build time (Levels.h) and *
*  browsable exactly like upstream's own multi-pack UI (TitleScreen.c) -       *
*  `SelectedLevelPack` is an index into `Levels.h`'s `Levels`/                 *
*  `PackLevelCounts`/`PackDisplayNames` arrays (a fixed, known set of 4 packs,  *
*  no runtime directory scan). `CLevelPackFile` (the original's runtime .bip-  *
*  TEXT parser, with its own per-level title/author/comment metadata) is       *
*  dropped entirely too - the baked `.lev` binary levels (Levels.h) carry only *
*  tile geometry, not that metadata (matching the scope `blips_vircon32`, the  *
*  native sibling port that originated these exact level files, itself         *
*  already chose - see Levels.h's own header comment). `UnlockedLevelsPerPack` *
*  (NOT part of upstream - upstream persisted one unlock-progress file PER     *
*  pack, matched by name) is new: with `PD_FILE_MAX_NAMED_FILES` (8) named-    *
*  file slots on this shim's memory card, one file per pack doesn't matter at  *
*  only 4 packs, but ONE shared save file (holding the whole array plus the    *
*  last-selected pack index) is simpler than 4 separate ones and matches       *
*  every other port's own established pattern for this exact problem (see     *
*  games/sokoban's own `UnlockedLevelsPerPack`). Split the POINTER multi-       *
*  declarator (`LCDBitmap *IMGBackground,*IMGFloor,...;`) into one             *
*  `extern LCDBitmap* Name;` line each - confirmed since the rubido port that   *
*  this dialect rejects a pointer multi-declarator outright (a plain, non-      *
*  pointer multi-declarator is fine, only the pointer form fails).             *
*  `unsigned long framecount...` -> plain `int` (no `unsigned`/`long` on this   *
*  dialect - every scalar is one 32-bit word regardless).                      *
***************************************************************************** */

#ifndef COMMON_H
#define COMMON_H

struct CWorldParts;

extern LCDBitmap* IMGBackground;
extern LCDBitmap* IMGFloor;
extern LCDBitmap* IMGBomb;
extern LCDBitmap* IMGDiamond;
extern LCDBitmap* IMGEmpty;
extern LCDBitmap* IMGTitleScreen;
extern LCDBitmap* IMGInstructions;
extern LCDBitmap* IMGIntro1;
extern LCDBitmap* IMGIntro2;
extern LCDBitmap* IMGIntro3;

// Player/Player2/Box/Wall/Explosion are all sprite-strip animations
// (AnimPhase selects a frame) - registered as real LCDBitmapTables, not
// plain LCDBitmaps, see CWorldPart.c's own header comment for why (the
// runtime crop this game relies on doesn't work on this shim's drawBitmap
// for a ROM-texture bitmap - same bug/fix class as games/rubido's peg.png
// and games/sokoban's player.png/box.png).
extern LCDBitmapTable* IMGPlayerTable;
extern LCDBitmapTable* IMGPlayer2Table;
extern LCDBitmapTable* IMGBoxTable;
extern LCDBitmapTable* IMGWallTable;
extern LCDBitmapTable* IMGExplosionTable;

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
extern int AskingQuestionID;
extern bool AskingQuestion;
extern bool showFPS;
extern bool paused;
extern PDButtons currButtons, prevButtons;
extern int framecount, frameUpStart, frameDownStart, frameLeftStart, frameRightStart, frameAStart;

// NOT part of upstream - the bake-time asset bridge, see vircon_assets.c
void registerBlipsAssets( void );

#endif
