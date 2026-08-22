/* *****************************************************************************
*  games/blips/src/Instructions.c                                             *
*  --------------------------------------------------------------------------- *
*  Port of the original Instructions.c - no dialect changes needed at all       *
*  (just a static image + A/B to go back).                                    *
***************************************************************************** */

void InstructionsInit( void )
{
    SelectMusic( musTitle );
}

void Instructions( void )
{
    if (GameState == GSInstructionsInit)
    {
        InstructionsInit();
        GameState = GSInstructions;
    }

    if (((currButtons & kButtonA) && !(prevButtons & kButtonA)) ||
        ((currButtons & kButtonB) && !(prevButtons & kButtonB)))
    {
        playMenuBackSound();
        GameState = GSTitleScreenInit;
    }
    pd->graphics->drawBitmap( IMGInstructions, 0, 0, kBitmapUnflipped );
}
