/* *****************************************************************************
*  games/blockdude/src/CommonVars.c                                           *
***************************************************************************** */

int showFps = 0;
bool showDebugInfo = false;
int FrameTime = 0, Frames = 0;
float CurrentMs = 0.0;

PDMenuItem* menuItem1 = NULL;
PDMenuItem* menuItem2 = NULL;
PlaydateAPI* pd;
PDButtons currButtons, prevButtons;

LCDBitmapTable* IMGFloor = NULL;
LCDBitmapTable* IMGPlayer = NULL;
LCDBitmapTable* IMGBox = NULL;
LCDBitmapTable* IMGEmpty = NULL;
LCDBitmapTable* IMGExit = NULL;
LCDBitmapTable* IMGFloorLeft = NULL;
LCDBitmapTable* IMGFloorRight = NULL;
LCDBitmapTable* IMGEarthGrassRight = NULL;
LCDBitmapTable* IMGEarthGrassLeft = NULL;
LCDBitmapTable* IMGEarthLeft = NULL;
LCDBitmapTable* IMGEarthRight = NULL;
LCDBitmapTable* IMGEarthMiddle = NULL;
LCDBitmapTable* IMGFloatingFloor = NULL;
LCDBitmapTable* IMGFloatingFloorLeft = NULL;
LCDBitmapTable* IMGFloatingFloorRight = NULL;
LCDBitmapTable* IMGFloatingFloorMiddle = NULL;
LCDBitmapTable* IMGTower = NULL;
LCDBitmapTable* IMGStartTower = NULL;
LCDBitmapTable* IMGTowerShaft = NULL;
LCDBitmapTable* IMGRoof1 = NULL;
LCDBitmapTable* IMGRoof2 = NULL;
LCDBitmapTable* IMGRoofCornerLeft = NULL;
LCDBitmapTable* IMGRoofCornerRight = NULL;
LCDBitmapTable* IMGRoofDownRight = NULL;
LCDBitmapTable* IMGRoofDownLeft = NULL;
LCDBitmapTable* IMGRoofCornerBoth = NULL;

LCDBitmap* IMGIntro1 = NULL;
LCDBitmap* IMGIntro2 = NULL;
LCDBitmap* IMGIntro3 = NULL;
LCDBitmap* IMGIntro4 = NULL;
LCDBitmap* IMGTitleScreen = NULL;

LCDFont* Nano;
LCDFont* Mini;
LCDFont* Mini2X;

int GameState = GSIntroInit;
int SelectedLevel = 0;
int NeedRedraw = 1;
int AskingQuestionID = -1;
int titleStep = tsMainMenu;
int titleSelection = 0;
int Option = opMusicSound;
int InstalledLevels = 0;
int CurrentLevelPackIndex = 0;
bool AskingQuestion = false;
bool FreeView = false;
int framecounter = 0;
CWorldParts* WorldParts;
int IntroScreenNr = 1;

void setPDPtr(PlaydateAPI* p)
{
    pd = p;
}
