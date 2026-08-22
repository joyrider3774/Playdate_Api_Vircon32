/* *****************************************************************************
*  games/blips/src/Common.c                                                   *
*  --------------------------------------------------------------------------- *
*  Port of the original Common.c - matching definitions for the trimmed-down   *
*  Common.h (see that file's own header comment for what was cut and why).    *
***************************************************************************** */

LCDBitmap* IMGBackground = NULL;
LCDBitmap* IMGFloor = NULL;
LCDBitmap* IMGBomb = NULL;
LCDBitmap* IMGDiamond = NULL;
LCDBitmap* IMGEmpty = NULL;
LCDBitmap* IMGTitleScreen = NULL;
LCDBitmap* IMGInstructions = NULL;
LCDBitmap* IMGIntro1 = NULL;
LCDBitmap* IMGIntro2 = NULL;
LCDBitmap* IMGIntro3 = NULL;

LCDBitmapTable* IMGPlayerTable = NULL;
LCDBitmapTable* IMGPlayer2Table = NULL;
LCDBitmapTable* IMGBoxTable = NULL;
LCDBitmapTable* IMGWallTable = NULL;
LCDBitmapTable* IMGExplosionTable = NULL;

LCDFont* font;
LCDFont* BigFont;
LCDFont* RobotoMedium;
int GameState = GSIntroInit;
int Selection = 0;
int InstalledLevels = 0;
int SelectedLevel = 0;
int SelectedLevelPack = 0;
int UnlockedLevels = 1;
int[NUMLEVELPACKS] UnlockedLevelsPerPack;
CWorldParts* WorldParts;
int AskingQuestionID = -1;
bool AskingQuestion = false;
bool showFPS = false;
bool paused = false;
PDButtons currButtons, prevButtons;
int framecount = 0, frameUpStart = 0, frameDownStart = 0, frameLeftStart = 0, frameRightStart = 0, frameAStart = 0;
