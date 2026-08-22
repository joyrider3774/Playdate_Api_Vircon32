/* *****************************************************************************
*  games/rubido/src/commonvars.c                                              *
*  --------------------------------------------------------------------------- *
*  Port of the original commonvars.c - dropped `<pd_api.h>`/`<stdbool.h>`      *
*  angle-bracket includes, split the pointer multi-declarators (see           *
*  commonvars.h's own header comment), `unsigned int` -> `int`.               *
***************************************************************************** */

LCDBitmap* IMGCredits;
LCDBitmapTable* IMGPeg;
LCDBitmap* IMGBackground;
LCDBitmap* IMGVeryEasy1;
LCDBitmap* IMGEasy1;
LCDBitmap* IMGHard1;
LCDBitmap* IMGVeryHard1;
LCDBitmap* IMGEasyInfo;
LCDBitmap* IMGVeryEasyInfo;
LCDBitmap* IMGHardInfo;
LCDBitmap* IMGVeryHardInfo;

//game
CSelector* GameSelector;
bool PrintFormShown = false;
CBoardParts* BoardParts; // boardparts instance that will hold all the boardparts
int Difficulty = VeryEasy;
int Moves = 0;
int[4] BestPegsLeft; // array that holds the best amount of pegs left for each difficulty

//titlescreen
CMainMenu* Menu;

//main
PDButtons prevButtons, currButtons;
int showFps = false;
int prevLogTime;
int FrameTime, Frames;
float CurrentMs;
bool BatteryMonitoring = false;
PlaydateAPI* pd;
PDMenuItem* menuItem1;
PDMenuItem* menuItem2;
PDMenuItem* menuItem3;
int GameState = GSTitleScreenInit; // the game state
LCDFont* Ash;

void setPDPtr( PlaydateAPI* p ) {
    pd = p;
}
