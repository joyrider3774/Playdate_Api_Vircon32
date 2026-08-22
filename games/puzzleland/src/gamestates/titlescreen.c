/* *****************************************************************************
*  games/puzzleland/src/gamestates/titlescreen.c                              *
*  --------------------------------------------------------------------------- *
*  Port of the original titlescreen.c - no dialect changes needed beyond the  *
*  `switch(TitleScreenSelector->Selection)` staying a real `switch` (only 4    *
*  cases, well under the ~25-case CPU-halt trap documented in CLAUDE.md's      *
*  waternet section - kept as a switch since it's small and safe).            *
***************************************************************************** */

CTitleScreenSelector* TitleScreenSelector;

void TitleScreenInit(void)
{
    DestroyMenuItems();
    TitleScreenSelector = CTitleScreenSelector_Create();
    Background = loadImageAtPath("graphics/title");
    SelectMusic(musTitle);
}

void TitleScreenDeInit(void)
{
    pd->graphics->freeBitmap(Background);
    CTitleScreenSelector_destroy(TitleScreenSelector);
}

void TitleScreen(void)
{
    if (GameState == GSTitleScreenInit)
    {
        TitleScreenInit();
        GameState -= GSInitDiff;
    }

    if ((currButtons & kButtonUp) && !(prevButtons & kButtonUp))
        CTitleScreenSelector_MoveUp(TitleScreenSelector);

    if ((currButtons & kButtonDown) && !(prevButtons & kButtonDown))
        CTitleScreenSelector_MoveDown(TitleScreenSelector);
    if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
    {
        playMenuSelectSound();
        switch (TitleScreenSelector->Selection)
        {
            case 1:
                Level = 0;
                GameState = GSOldManSpeakingInit;
                break;
            case 2:
                GameState = GSPasswordEntryInit;
                break;
            case 3:
                GameState = GSOptionsInit;
                break;
            case 4:
                GameState = GSCreditsInit;
                break;
        }
    }
    pd->graphics->clear(kColorWhite);
    pd->graphics->setBackgroundColor(kColorWhite);
    pd->graphics->setClipRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    pd->graphics->drawBitmap(Background, 0, 0, kBitmapUnflipped);

    CTitleScreenSelector_Draw(TitleScreenSelector);

    if (GameState != GSTitleScreen)
        TitleScreenDeInit();
}
