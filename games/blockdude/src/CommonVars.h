/* *****************************************************************************
*  games/blockdude/src/CommonVars.h                                           *
*  --------------------------------------------------------------------------- *
*  Port of the global-variable half of the original commonvars.h (the         *
*  #define half moved to Defines.h - see that file's own header comment for   *
*  the full list of what was dropped and why: level editor, CSelector,        *
*  GetString, dynamic level-pack scanning, multi-skin loading, font-scale).   *
*  `int`/`bool`/`float` all keep their normal meaning here - only    *
*  plain `unsigned` (no `int`) doesn't exist in this dialect, not `unsigned   *
*  int` itself (confirmed against every other port in this project).         *
***************************************************************************** */

#ifndef COMMONVARS_H
#define COMMONVARS_H

struct CWorldParts;
struct CWorldPart;

extern int FrameTime, Frames;
extern float CurrentMs;
extern int GameState, showFps;
extern PlaydateAPI* pd;
extern PDButtons currButtons, prevButtons;
extern PDMenuItem* menuItem1;
extern PDMenuItem* menuItem2;

extern LCDBitmapTable* IMGFloor;
extern LCDBitmapTable* IMGPlayer;
extern LCDBitmapTable* IMGBox;
extern LCDBitmapTable* IMGEmpty;
extern LCDBitmapTable* IMGExit;
extern LCDBitmapTable* IMGFloorLeft;
extern LCDBitmapTable* IMGFloorRight;
extern LCDBitmapTable* IMGEarthGrassRight;
extern LCDBitmapTable* IMGEarthGrassLeft;
extern LCDBitmapTable* IMGEarthLeft;
extern LCDBitmapTable* IMGEarthRight;
extern LCDBitmapTable* IMGEarthMiddle;
extern LCDBitmapTable* IMGFloatingFloor;
extern LCDBitmapTable* IMGFloatingFloorLeft;
extern LCDBitmapTable* IMGFloatingFloorRight;
extern LCDBitmapTable* IMGFloatingFloorMiddle;
extern LCDBitmapTable* IMGTower;
extern LCDBitmapTable* IMGStartTower;
extern LCDBitmapTable* IMGTowerShaft;
extern LCDBitmapTable* IMGRoof1;
extern LCDBitmapTable* IMGRoof2;
extern LCDBitmapTable* IMGRoofCornerLeft;
extern LCDBitmapTable* IMGRoofCornerRight;
extern LCDBitmapTable* IMGRoofDownRight;
extern LCDBitmapTable* IMGRoofDownLeft;
extern LCDBitmapTable* IMGRoofCornerBoth;

extern LCDBitmap* IMGIntro1;
extern LCDBitmap* IMGIntro2;
extern LCDBitmap* IMGIntro3;
extern LCDBitmap* IMGIntro4;
extern LCDBitmap* IMGTitleScreen;

extern LCDFont* Nano;
extern LCDFont* Mini;
extern LCDFont* Mini2X;

extern int SelectedLevel;
extern int NeedRedraw;
extern int AskingQuestionID;
extern int titleStep;
extern int titleSelection;
extern int Option;
extern int InstalledLevels;
extern int CurrentLevelPackIndex;
extern bool AskingQuestion;
extern bool FreeView;
extern bool showDebugInfo;
extern CWorldParts* WorldParts;
extern int framecounter;
extern int IntroScreenNr;

void setPDPtr(PlaydateAPI* p);

#endif
