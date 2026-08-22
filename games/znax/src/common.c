/* *****************************************************************************
*  games/znax/src/common.c                                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original common.c - same conversions as common.h's own header  *
*  comment (split pointer multi-declarators, drop fixed-width/long types).    *
***************************************************************************** */

LCDBitmap* IMG_timeover = NULL;
LCDBitmap* IMG_highscores = NULL;
LCDBitmap* IMG_background = NULL;
LCDBitmap* IMG_ready = NULL;
LCDBitmap* IMG_go = NULL;
LCDBitmap* IMG_intro1 = NULL;
LCDBitmap* IMG_intro2 = NULL;
LCDBitmap* IMG_titlescreen = NULL;
LCDBitmap* IMG_credits = NULL;
LCDBitmap* IMG_cursor = NULL;
LCDBitmap* IMG_play1 = NULL;
LCDBitmap* IMG_play2 = NULL;
LCDBitmap* IMG_highscores1 = NULL;
LCDBitmap* IMG_highscores2 = NULL;
LCDBitmap* IMG_credits1 = NULL;
LCDBitmap* IMG_credits2 = NULL;
LCDBitmap* IMG_selectgametype = NULL;
LCDBitmap* IMG_fixedtimer1 = NULL;
LCDBitmap* IMG_fixedtimer2 = NULL;
LCDBitmap* IMG_relativetimer1 = NULL;
LCDBitmap* IMG_relativetimer2 = NULL;
LCDBitmapTable* IMG_blocks = NULL;

bool GlobalSoundEnabled = true;
int Timer = 150, AddToScore = 0;
int GameState = GSIntro;
PDMenuItem* menu1 = NULL;
PDMenuItem* menu2 = NULL;
PDMenuItem* menu3 = NULL;
int Score;
int GameType = Fixed;
SaveData saveData;
CSelector* Selector;
CGameTypeMenu* MenuGameType;
int Time;
int ScoreTimer;
int Counter;
CMainMenu* MainMenu;
PDButtons currButtons, prevButtons;
int movesLeft = 0;
LCDFont* font;
