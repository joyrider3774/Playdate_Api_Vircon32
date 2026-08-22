/* *****************************************************************************
*  games/formula1/src/commonvars.h                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original commonvars.h. Dialect changes from upstream:          *
*   - `#include <stdlib.h>`/`<stdbool.h>`/`<stdio.h>` dropped (angle-bracket   *
*     includes don't exist on this platform at all; `bool` is a builtin type  *
*     already, no header needed).                                             *
*   - `extern bool EnemyStates[3][3];` -> `extern bool[3][3] EnemyStates;`     *
*     (array-declarator type/name order, VIRCON32_C_DIALECT.md SS2).            *
*   - `extern LCDBitmap *Player, *Enemy, *Background, * QRCode;` -> dropped    *
*     QRCode (see README.md's QR-code scope note) AND dropped the repeated    *
*     `*` before each subsequent name - `Type* a, *b;` is a REJECTED POINTER  *
*     multi-declarator on this platform ("expected identifier"); plain        *
*     `Type* a, b;` works and makes every name in the list `Type*` anyway     *
*     (VIRCON32_C_DIALECT.md SS3 - "multiple declarations share the full       *
*     type, including pointer-ness"), same finding this project already hit   *
*     porting KaesuGaesu/Rubido.                                              *
*   - `verifyCode`/`QRCode` externs removed entirely - the whole online       *
*     score-submission feature they backed is out of scope for this port.    *
***************************************************************************** */
#ifndef commonvars_h
#define commonvars_h

#include "pd_api.h"

#define FRAMERATE 50

#define gsGame 0
#define gsIntro 1
#define gsGameIntro 2
#define gsGameOver 3

#define gsInitDiff 50

#define gsInitGame (gsInitDiff + gsGame)
#define gsInitIntro (gsInitDiff + gsIntro)
#define gsInitGameIntro (gsInitDiff + gsGameIntro)
#define gsInitGameOver (gsInitDiff + gsGameOver)

extern int gameState, debugMode;
extern bool[3][3] EnemyStates;
extern bool[3] PlayerStates;
extern int HitPosition, LivesLost;
extern int Teller, FlashesDelay, Flashes, Delay, Score;
extern bool CanMove, CrashSoundPlayed;

extern PDMenuItem* resetHiScoreMenuItem;
extern PlaydateAPI* pd;
extern PDButtons currButtons, prevButtons;
extern LCDBitmap* Player, Enemy, Background;
extern LCDBitmapTable* introFont, lcdFont;
extern int frames;
void setPDPtr(PlaydateAPI* p);

#endif
