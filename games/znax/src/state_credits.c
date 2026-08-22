/* *****************************************************************************
*  games/znax/src/state_credits.c                                             *
*  --------------------------------------------------------------------------- *
*  Direct port of the original state_credits.c - no changes needed.           *
***************************************************************************** */

void CreditsInit()
{

}

void Credits()
{
    if (GameState == GSCreditsInit)
    {
        CreditsInit();
        GameState = GSCredits;
    }

    if (((currButtons & kButtonA) && !(prevButtons & kButtonA)) ||
        ((currButtons & kButtonB) && !(prevButtons & kButtonB)))
    {
        GameState = GSTitleScreenInit;
        playMenuBackSound();
    }

    pd->graphics->drawBitmap(IMG_titlescreen, 0, 0, kBitmapUnflipped);
    pd->graphics->drawBitmap(IMG_credits, 48, 76, kBitmapUnflipped);
}
