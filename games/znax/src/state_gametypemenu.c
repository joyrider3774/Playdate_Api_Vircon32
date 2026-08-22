/* *****************************************************************************
*  games/znax/src/state_gametypemenu.c                                        *
*  --------------------------------------------------------------------------- *
*  Direct port of the original state_gametypemenu.c - no changes needed.      *
***************************************************************************** */

void GameTypeMenuInit()
{
    GameType = Fixed;
}
void GameTypeMenu()
{
    if (GameState == GSGameTypeMenuInit)
    {
        GameTypeMenuInit();
        GameState = GSGameTypeMenu;
    }
    if ((currButtons & kButtonUp) && !(prevButtons & kButtonUp))
        CGameTypeMenu_NextItem(MenuGameType);
    if ((currButtons & kButtonDown) && !(prevButtons & kButtonDown))
        CGameTypeMenu_PreviousItem(MenuGameType);
    if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
    {
        playMenuAcknowlege();
        switch(CGameTypeMenu_GetSelection(MenuGameType))
        {
            case Fixed:
                GameType = Fixed;
                break;
            case Relative:
                GameType = Relative;
                break;
        }
        GameState = GSReadyGoInit;
    }
    if ((currButtons & kButtonB) && !(prevButtons & kButtonB))
    {
        playMenuBackSound();
        GameState = GSTitleScreenInit;
    }
    CGameTypeMenu_Draw(MenuGameType);
}
