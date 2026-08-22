/* *****************************************************************************
*  games/blips/src/Defines.h                                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original Defines.h. Plain #define int constants throughout,     *
*  matching this dialect's own no-`enum` convention already (see               *
*  VIRCON32_C_DIALECT.md / CLAUDE.md - no `enum` keyword at all on this        *
*  platform, not even tagged). `GameStates` (originally a tagged `enum` in     *
*  Common.h) is folded in here as plain `#define`s too, same treatment.        *
*  Dropped `MaxLevelPacks`/`MaxLevelPackNameLength` (dynamic-pack-name         *
*  bookkeeping - no runtime pack scanning any more, see Common.h's own header  *
*  comment) and every level-editor-only `IDXxx` question-dialog id             *
*  (`IDSolvedLevelLevelEditorMode`/`IDPlayerDiedLevelEditorMode`/               *
*  `IDDeleteAllParts`/`IDDeleteLevelPack`/`IDDeleteLevel`/`IDBipExported`/       *
*  `IDBipRefuseExport`/`IDMaxLevelsLevelPack`/`IDCurrentLevelNotSaved` - see    *
*  README.md's "Scope: the level editor is cut" section).                     *
***************************************************************************** */

#ifndef DEFINES_H
#define DEFINES_H

#define ORIG_WINDOW_WIDTH 400
#define ORIG_WINDOW_HEIGHT 240
#define TileWidth 16
#define TileHeight 16
#define FPS 30
#define UI_WIDTH_SCALE 1.25
#define UI_HEIGHT_SCALE 1.10

#define NrOfRows 50
#define NrOfCols 50
#define NrOfColsVisible (ORIG_WINDOW_WIDTH / TileWidth)
#define NrOfRowsVisible (ORIG_WINDOW_HEIGHT / TileHeight)

#define IDEmpty 1
#define IDPlayer 2
#define IDBox 3
#define IDFloor 4
#define IDBomb 5
#define IDWall 6
#define IDDiamond 7
#define IDPlayer2 8
#define IDBox1 9
#define IDBox2 10
#define IDBoxBomb 11
#define IDBoxWall 12
#define IDWallBreakable 13
#define IDExplosion 14

#define ZPlayer 10
#define ZDiamond 3
#define ZWall 4
#define ZBox 6
#define ZBomb 3
#define ZFloor 1
#define ZBoxBomb 5
#define ZExplosion 15

#define IDSolvedLevelNextUnlocked 2
#define IDSolvedLastLevel 3
#define IDSolvedEarlierLevel 4
#define IDNoLevelsInPack 7
#define IDRestartLevel 9
#define IDLevelNotUnlocked 13
#define IDPlayerDied 15

#define MenuUpdateTicks 5

// GameStates - a tagged `enum` in the original Common.h, `#define` ints here
// (no `enum` keyword at all on this dialect).
#define GSTitleScreen 0
#define GSCredits 1
#define GSIntro 2
#define GSGame 3
#define GSStageSelect 4
#define GSOptions 5
#define GSInstructions 6

#define GSTitleScreenInit 51
#define GSCreditsInit 52
#define GSIntroInit 53
#define GSGameInit 54
#define GSStageSelectInit 55
#define GSOptionsInit 56
#define GSInstructionsInit 57

#endif
