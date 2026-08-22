/* *****************************************************************************
*  games/deathstarshooter/src/graphics.h                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original graphics.h. `#include <stdio.h>`/`<stdlib.h>` dropped  *
*  (angle-bracket includes rejected, and neither header's contents were       *
*  actually used beyond what pd_api.h/game.h already bring in). `const char*` *
*  -> `int*` throughout (no `const char*`/no plain `char` string type on this  *
*  platform - strings are `int[]`/`int*`, VIRCON32_C_DIALECT.md #2).           *
***************************************************************************** */

#ifndef DEATHSTARSHOOTER_GRAPHICS_H
#define DEATHSTARSHOOTER_GRAPHICS_H

#include "pd_api.h"
#include "game.h"

void loadAllBitmaps(PlaydateAPI* pd);
LCDBitmap* loadImageAtPath(int* path, PlaydateAPI* pd);
void drawWelcomeScreen(PlaydateAPI* pd);
void drawGameScreen(PlaydateAPI* pd, GameInfo* gameInfo, LCDFont* font, LCDFont* bigFont);
void drawGameOverScreen(PlaydateAPI* pd, GameInfo* gameInfo, LCDFont* font);
void drawCrankOutScreen(PlaydateAPI* pd);

#endif //DEATHSTARSHOOTER_GRAPHICS_H
