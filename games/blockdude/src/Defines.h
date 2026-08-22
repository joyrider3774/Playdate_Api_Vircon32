/* *****************************************************************************
*  games/blockdude/src/Defines.h                                              *
*  --------------------------------------------------------------------------- *
*  Port of the original commonvars.h's #define block only (the extern global   *
*  declarations moved to CommonVars.h - split the same way sokoban split       *
*  Defines.h from Common.h, so every other header can pull in just the         *
*  constants without dragging in the full global-variable list).               *
*                                                                               *
*  Dropped vs. upstream (all level-editor-only, see README's "Scope" section): *
*  InstalledLevelsLevelEditor, MaxLevelPacks, MaxLenLevelPackName, GroupNone   *
*  (kept - still referenced by CWorldPart's Group field type range), the       *
*  spPack/spCreate/spDelete/spOptimize/spCount "select pack" UI states, the    *
*  tsLevelEditorMode/tsSelectPack title states, GSLevelEditor(+Init), the      *
*  qsErr-family/qsNotSaved/qsClearLevel/qsOptimizePack/qsDelPack/qsAllDone     *
*  question                                                                   *
*  IDs (level-editor validation dialogs). mmLevelEditor is repurposed as       *
*  mmDavyPack (the game's second, "Davy" bonus level pack, baked into the ROM  *
*  and reachable from the main menu now that there's no level-editor "select   *
*  pack" browser to surface it through - see README). opFontSize/opSkin are    *
*  dropped from the Options cycle (single baked skin, no font-scale idiom -    *
*  see README's "Scope" section for the full reasoning on both cuts).         *
***************************************************************************** */

#ifndef DEFINES_H
#define DEFINES_H

#define FRAMERATE 30
#define GameMoveSpeed 3
#define PlayerAnimDelay 5
#define FrameDelayInput 1
#define ViewportMove 3

#define WINDOW_WIDTH 400
#define WINDOW_HEIGHT 240
#define HALFWINDOWWIDTH 200
#define HALFWINDOWHEIGHT 120
#define TileWidth 16
#define TileHeight 16
#define NrOfRowsVisible (WINDOW_HEIGHT / TileHeight)
#define NrOfColsVisible (WINDOW_WIDTH / TileWidth)
#define NrOfRows 50
#define NrOfCols 50

// two baked level packs - the real, unmodified game's default 21-level pack
// (upstream's un-named root "levels/" pack) and its "davy" bonus pack (see
// README's "Scope" section)
#define NrOfLevelPacks 2
#define PackDefault 0
#define PackDavy 1
#define MaxLevelsPerPack 21

#define IDEmpty 1
#define IDPlayer 2
#define IDBox 3
#define IDFloor 4
#define IDExit 5

#define IDEarthGrassLeft 6
#define IDEarthGrassRight 7
#define IDEarthLeft 8
#define IDEarthMiddle 9
#define IDEarthRight 10
#define IDFloatingFloor 11
#define IDFloatingFloorLeft 12
#define IDFloatingFloorMiddle 13
#define IDFloatingFloorRight 14
#define IDFloorLeft 15
#define IDFloorRight 16
#define IDTower 17
#define IDStartTower 18
#define IDTowerShaft 19
#define IDRoof1 20
#define IDRoof2 21
#define IDRoofCornerLeft 22
#define IDRoofCornerRight 23
#define IDRoofCornerBoth 24
#define IDRoofDownRight 25
#define IDRoofDownLeft 26

#define GroupNone 10
#define GroupExit 0
#define GroupFloor 1
#define GroupBox 2
#define GroupPlayer 3
#define NrOfGroups 4

#define AnimBaseLeft 0
#define AnimBaseRight 4
#define AnimBaseLeftJump 8
#define AnimBaseRightJump 12

#define mmStartGame 0
#define mmDavyPack 1
#define mmOptions 2
#define mmCredits 3
#define mmCount 4

#define opMusicSound 0
#define opInverted 1
#define opCount 2

#define tsMainMenu 0
#define tsOptions 1
#define tsCredits 2

#define GSDiff 50

#define GSTitleScreen 0
#define GSIntro 1
#define GSGame 2
#define GSStageClear 3
#define GSStageSelect 4

#define GSIntroInit GSIntro + GSDiff
#define GSGameInit GSGame + GSDiff
#define GSStageClearInit GSStageClear + GSDiff
#define GSTitleScreenInit GSTitleScreen + GSDiff
#define GSStageSelectInit GSStageSelect + GSDiff

#define qsNotUnlocked 6
#define qsSolvedNotLastLevel 7
#define qsSolvedLastLevel 8
#define qsSolvedLevel 9
#define qsQuitPlaying 10
#define qsCredits 15

#endif
