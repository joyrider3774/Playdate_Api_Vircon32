/* *****************************************************************************
*  games/formula1/src/commonvars.c                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original commonvars.c - see commonvars.h's header comment for  *
*  the dialect changes (pointer multi-declarator fix, QRCode/verifyCode       *
*  removed).                                                                   *
***************************************************************************** */
#include "commonvars.h"
#include "pd_api.h"

int gameState, debugMode;

PDMenuItem* resetHiScoreMenuItem;
PlaydateAPI* pd;
PDButtons currButtons, prevButtons;
LCDBitmap* Player, Enemy, Background;
LCDBitmapTable* introFont, lcdFont;
bool[3][3] EnemyStates;
bool[3] PlayerStates;
int HitPosition, LivesLost;
int Teller, FlashesDelay, Flashes, Delay, Score;
bool CanMove, CrashSoundPlayed;
int frames;
void setPDPtr(PlaydateAPI* p) {
    pd = p;
}
