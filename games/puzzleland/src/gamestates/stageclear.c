/* *****************************************************************************
*  games/puzzleland/src/gamestates/stageclear.c                               *
*  --------------------------------------------------------------------------- *
*  Port of the original stageclear.c - no dialect changes needed.             *
***************************************************************************** */

bool KaderVisible;

void StageClearInit(void)
{
    CreateOtherMenuItems();
    KaderVisible = true;
}

void StageClearDeInit(void)
{
}

void StageClear(void)
{
    if (GameState == GSStageClearInit)
    {
        StageClearInit();
        GameState -= GSInitDiff;
    }

    if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
        GameState = GSOldManSpeakingInit;
    if ((currButtons & kButtonB) && !(prevButtons & kButtonB))
        KaderVisible = !KaderVisible;

    pd->graphics->clear(kColorBlack);
    pd->graphics->setBackgroundColor(kColorBlack);
    pd->graphics->setClipRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);

    pd->graphics->drawBitmap(RoomBackground, 0, 0, kBitmapUnflipped);
    DrawPanel();
    DrawPlayField();
    if (KaderVisible)
    {
        int w;
        pd->graphics->getBitmapData(StageClearKader, &w, NULL, NULL, NULL, NULL);
        pd->graphics->drawBitmap(StageClearKader, (WINDOW_WIDTH - w) >> 1, YOffsetGame + 75, kBitmapUnflipped);
    }

    if (GameState != GSStageClear)
        StageClearDeInit();
}
