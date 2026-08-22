/* *****************************************************************************
*  games/puzzleland/src/gameobjects/ctitlescreenselector.c                    *
*  --------------------------------------------------------------------------- *
*  Port of the original ctitlescreenselector.c - `y` given an explicit        *
*  default before the switch (see coptionsselector.c's own header comment     *
*  for why).                                                                  *
***************************************************************************** */

CTitleScreenSelector* CTitleScreenSelector_Create(void)
{
    CTitleScreenSelector* Result = pd->system->realloc(NULL, sizeof(CTitleScreenSelector));
    Result->Image = loadImageAtPath("graphics/titleselector");
    Result->Selection = 1;
    return Result;
}

void CTitleScreenSelector_MoveUp(CTitleScreenSelector* selector)
{
    if (selector->Selection > 1)
    {
        selector->Selection--;
        playMenuSound();
    }
}

void CTitleScreenSelector_MoveDown(CTitleScreenSelector* selector)
{
    if (selector->Selection < 4)
    {
        selector->Selection++;
        playMenuSound();
    }
}

void CTitleScreenSelector_Draw(CTitleScreenSelector* selector)
{
    int y = 66;
    if (selector->Selection == 2)
        y = 100;
    else if (selector->Selection == 3)
        y = 136;
    else if (selector->Selection == 4)
        y = 175;
    pd->graphics->drawBitmap(selector->Image, 71, y, kBitmapUnflipped);
}

void CTitleScreenSelector_destroy(CTitleScreenSelector* selector)
{
    pd->graphics->freeBitmap(selector->Image);
    pd->system->realloc(selector, 0);
}
