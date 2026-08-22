/* *****************************************************************************
*  games/blips/src/Intro.c                                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original Intro.c - no dialect changes needed at all (a 3-screen  *
*  timed slideshow, skippable with A/B).                                       *
***************************************************************************** */

int IntroScreenNr = 0;

void IntroInit( void )
{
    IntroScreenNr = 0;
}

void Intro( void )
{
    if (GameState == GSIntroInit)
    {
        IntroInit();
        GameState = GSIntro;
    }

    if (currButtons & kButtonDown)
        showFPS = true;

    if ((currButtons & kButtonA) || (currButtons & kButtonB))
    {
        GameState = GSTitleScreenInit;
    }

    if (framecount % 80 == 0)
    {
        IntroScreenNr++;
        if (IntroScreenNr > 3)
        {
            GameState = GSTitleScreenInit;
            return;
        }
    }

    switch (IntroScreenNr)
    {
        case 1:
            pd->graphics->drawBitmap( IMGIntro1, 0, 0, kBitmapUnflipped );
            break;
        case 2:
            pd->graphics->drawBitmap( IMGIntro2, 0, 0, kBitmapUnflipped );
            break;
        case 3:
            pd->graphics->drawBitmap( IMGIntro3, 0, 0, kBitmapUnflipped );
            break;
    }
}
