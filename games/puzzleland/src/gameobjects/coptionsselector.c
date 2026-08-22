/* *****************************************************************************
*  games/puzzleland/src/gameobjects/coptionsselector.c                        *
*  --------------------------------------------------------------------------- *
*  Port of the original coptionsselector.c - `y` initialized to 0 before the  *
*  switch (upstream left it possibly-uninitialized if `Selection` were ever   *
*  outside 1..2, which it never is here - `MoveDown` caps it at 2 - but an    *
*  explicit default is cheap insurance and matches this project's own         *
*  "uninitialized globals" caution from games/pdxlander).                     *
***************************************************************************** */

COptionsSelector* COptionsSelector_Create(void)
{
    COptionsSelector* Result = pd->system->realloc(NULL, sizeof(COptionsSelector));
    Result->Image = loadImageAtPath("graphics/optionsselect");
    Result->Selection = 1;
    return Result;
}

void COptionsSelector_Draw(COptionsSelector* Selector)
{
    int y = 65;
    if (Selector->Selection == 2)
        y = 95;
    else if (Selector->Selection == 3)
        y = 125;
    pd->graphics->drawBitmap(Selector->Image, 75, y, kBitmapUnflipped);
}

int COptionsSelector_GetSelection(COptionsSelector* Selector)
{
    return Selector->Selection;
}

void COptionsSelector_MoveDown(COptionsSelector* Selector)
{
    if (Selector->Selection < 2)
    {
        Selector->Selection++;
        playMenuSound();
    }
}

void COptionsSelector_MoveUp(COptionsSelector* Selector)
{
    if (Selector->Selection > 1)
    {
        Selector->Selection--;
        playMenuSound();
    }
}

void COptionsSelector_Destroy(COptionsSelector* Selector)
{
    pd->graphics->freeBitmap(Selector->Image);
    pd->system->realloc(Selector, 0);
}
