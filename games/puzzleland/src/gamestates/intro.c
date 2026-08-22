/* *****************************************************************************
*  games/puzzleland/src/gamestates/intro.c                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original intro.c. SIMPLIFIED per explicit user instruction     *
*  (real-device feedback on review builds of this port), not a bug fix -      *
*  two rounds:                                                                *
*   1. Upstream's growing-rectangle crossfade/mask reveal effect (originally  *
*      ported faithfully via `pushContext`+`setBitmapMask`+`fillRect`, all    *
*      real, working primitives on this shim) was cut entirely - the user     *
*      asked for the intro to just show its bitmap plainly, no effect         *
*      layered on top.                                                       *
*   2. Upstream then shows a SECOND image (`graphics/title`, a preview of     *
*      the title screen background) before transitioning to the real title   *
*      screen - the user asked to drop that second screen too: show the      *
*      first intro bitmap ("graphics/intro"), then go straight to             *
*      `GSTitleScreenInit`. `Pict3`/`graphics/title` is no longer loaded by   *
*      this state at all (TitleScreenInit already loads it separately for    *
*      the real title screen).                                               *
***************************************************************************** */

LCDBitmap* Pict2;
int screenDelay = 0;

    #define IntroScreenFrames 90

void IntroInit(void)
{
    screenDelay = IntroScreenFrames;
    Pict2 = loadImageAtPath("graphics/intro");
    CreateOtherMenuItems();
}

void IntroDeInit(void)
{
    pd->graphics->freeBitmap(Pict2);
}

void Intro(void)
{
    if (GameState == GSIntroInit)
    {
        IntroInit();
        GameState -= GSInitDiff;
    }

    if (screenDelay > 0)
        screenDelay--;
    else
        GameState = GSTitleScreenInit;

    if (GameState == GSIntro)
    {
        if (((currButtons & kButtonA) && (!(prevButtons & kButtonA))) ||
            ((currButtons & kButtonB) && (!(prevButtons & kButtonB))))
            GameState = GSTitleScreenInit;

        if (currButtons & kButtonUp)
            showFps = true;

        pd->graphics->drawBitmap(Pict2, 0, 0, kBitmapUnflipped);
    }

    if (GameState != GSIntro)
        IntroDeInit();
}
