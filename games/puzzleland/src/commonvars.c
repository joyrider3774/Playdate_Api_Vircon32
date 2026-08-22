/* *****************************************************************************
*  games/puzzleland/src/commonvars.c                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original commonvars.c - see commonvars.h's own header comment   *
*  for the full list of dialect changes (POINTER multi-declarator splits,      *
*  `char`->`int`, dropped dead `Screen`/`font` globals, `unsigned`->`int`).    *
***************************************************************************** */

int*[36] LevelPasswords = {"DAVY","DISK","TREE","SEAL",
                           "OPEN","LION","WINE","GROW",
                           "FOOD","DUEL","MEAT","FLEE",
                           "DUST","LOST","HELP","MILK",
                           "SAFE","DULL","SAVE","BEER",
                           "BILL","BLOW","BIKE","VENT",
                           "ROOM","HOOD","MOOD","FEAR",
                           "REEF","POLE","BEEF","SONG",
                           "HOPE","BLUE","MAIL","MONK"};
int[4][7] Letters = {{'A','B','C','D','E','F','G'},
                      {'H','I','J','K','L','M','N'},
                      {'O','P','Q','R','S','T','U'},
                      {'V','W','X','Y','Z','0','0'}};

PlaydateAPI* pd;
PDButtons currButtons, prevButtons;
int prevLogTime = 0;
int showFps = ShowFpsDefault;
int GameMoveCoolDown, PasswordEntryCoolDown;

//common stuff
LCDBitmap* Background = NULL;
LCDBitmap* Text = NULL;
CFairy* Fairy;
LCDFont* Nano;
LCDFont* Mini;
LCDFont* Mini2X;
LCDFont* Ash;

//Game Stuff
int GameState = GSIntroInit;
int Level;
CHand* Hand;
bool NeedGameReset = false;
int StartTime, EndTime;
int OldTime = 0;
PDMenuItem* menuItem1 = NULL;
PDMenuItem* menuItem2 = NULL;
PDMenuItem* menuItem3 = NULL;

//Puzzle Game Stuff
LCDBitmap* BlockImage;
LCDBitmap* BlockActiveImage;
LCDBitmap*[BorderCount] BorderImages;
int[2][Cols][Rows] PlayField;
bool BlockActive;

//stage Clear Stuff
LCDBitmap* RoomBackground = NULL;
LCDBitmap* StageClearKader = NULL;

//Next Stage Stuff
LCDBitmap* Bridge = NULL;
LCDBitmapTable* BridgeFrames = NULL;
LCDBitmap* PrevLevel = NULL;
LCDBitmap* NextLevel = NULL;

int FrameTime, Frames;
float CurrentMs;

void setPDPtr(PlaydateAPI* p) {
    pd = p;
}
