/* *****************************************************************************
*  games/znax/src/state_intro.c                                               *
*  --------------------------------------------------------------------------- *
*  Direct port of the original state_intro.c - no changes needed.             *
***************************************************************************** */

int IntroScreenNr;

void IntroInit()
{
    IntroScreenNr = 1;
    Time = pd->system->getCurrentTimeMilliseconds();
}

void Intro()
{
    if(GameState == GSIntroInit)
    {
        IntroInit();
        GameState = GSIntro;
    }
    if(((currButtons & kButtonA) && !(prevButtons & kButtonA)) ||
        ((currButtons & kButtonB) && !(prevButtons & kButtonB)))
    {
        GameState = GSTitleScreenInit;
        playWelcomeSound();
    }


    switch(IntroScreenNr)
    {
        case 1 :
            pd->graphics->drawBitmap(IMG_intro1, 0, 0, kBitmapUnflipped);
            break;
        case 2 :
            pd->graphics->drawBitmap(IMG_intro2, 0, 0, kBitmapUnflipped);
            break;
    }

    if(Time + 3700 < pd->system->getCurrentTimeMilliseconds())
    {
        IntroScreenNr++;
        if (IntroScreenNr > 2)
        {
            GameState = GSTitleScreenInit;
            playWelcomeSound();
        }
        Time = pd->system->getCurrentTimeMilliseconds();
    }

}
