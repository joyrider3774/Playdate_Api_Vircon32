/* *****************************************************************************
*  games/formula1/src/intro.c                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original intro.c - only `#include <stdint.h>` dropped (angle-  *
*  bracket includes don't exist on this platform, and nothing here actually   *
*  needed a fixed-width type). Everything else - the "WILLEMS DAVY" /         *
*  "PRESENTS" title-card sequence, the `ay` slide-away countdown,             *
*  `pd->display->getHeight()` - is a real, working call on this shim          *
*  unchanged.                                                                 *
***************************************************************************** */
#include "commonvars.h"
#include "pd_api.h"
#include "printfuncs.h"
#include "intro.h"

#define FRAMEDELAY 60


int ay;

void initIntro(void)
{
    ay = pd->display->getHeight();
}

void intro(void)
{
    if (gameState == gsInitIntro)
    {
        initIntro();
        gameState -= gsInitDiff;
    }

    frames++;
    pd->graphics->clear(kColorBlack);
    if (frames < FRAMEDELAY)
    {
        printMessage(introFont, (14 - 12) >> 1, 4, 24, "WILLEMS DAVY");
    }
    else
    {
        if (frames < FRAMEDELAY *2)
        {
            printMessage(introFont, (14-8) >> 1, 4, 24, "PRESENTS");
        }
        else
        {
            if(ay > 0)
            {
                ay -= 10;
            }
            else
            {
                gameState = gsInitGameIntro;
            }
        }
    }

    if (((currButtons & kButtonA) && (!(prevButtons & kButtonA))) ||
        ((currButtons & kButtonB) && (!(prevButtons & kButtonB))))
    {
        gameState = gsInitGameIntro;
    }

    if (currButtons & kButtonUp)
    {
        debugMode = 1;
    }
}
