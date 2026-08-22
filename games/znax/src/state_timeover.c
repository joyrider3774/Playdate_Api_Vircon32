/* *****************************************************************************
*  games/znax/src/state_timeover.c                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original state_timeover.c - wrapped the `case 0:` block in     *
*  braces (declaring `timeover_width`/`timeover_height` directly inside a     *
*  bare, unbraced switch case) since this dialect's own local-variable-       *
*  declaration rules are stricter than real C's about this - a defensive,     *
*  always-safe change regardless.                                            *
***************************************************************************** */

void TimeOverInit()
{
    Time = pd->system->getCurrentTimeMilliseconds() + 1250;
    Counter=0;
    Timer = 0;
    CWorldParts_DeSelect(World, false);
}

void TimeOver()
{

    if (GameState == GSTimeOverInit)
    {
        TimeOverInit();
        GameState = GSTimeOver;
    }
    if ((currButtons & kButtonB) && !(prevButtons & kButtonB))
    {
        playMenuBackSound();
        GameState = GSTitleScreenInit;
    }

    CWorldParts_Draw(World);
    switch(Counter)
    {
        case 0 :
        {
            int timeover_width, timeover_height;
            pd->graphics->getBitmapData(IMG_timeover, &timeover_width, &timeover_height, NULL, NULL, NULL);
            pd->graphics->drawBitmap(IMG_timeover, (WINDOW_WIDTH - timeover_width) >> 1, (WINDOW_HEIGHT - timeover_height) >> 1, kBitmapUnflipped);
            break;
        }
    }
    DrawStatusBar();
    if (Time < pd->system->getCurrentTimeMilliseconds())
    {
        GameState = GSGetHighScoreNameInit;
    }
}
