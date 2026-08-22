/* *****************************************************************************
*  games/puzzleland/src/gamestates/credits.c                                  *
*  --------------------------------------------------------------------------- *
*  Port of the original credits.c - `char *Tekst = "..."` -> `int* Tekst`,    *
*  `size_t CreditsNrOfChars` -> `int CreditsNrOfChars` (no `size_t`).         *
***************************************************************************** */

int CreditsNrOfChars;

void CreditsInit(void)
{
    CreateOtherMenuItems();
    CreditsNrOfChars = 0;
    Background = loadImageAtPath("graphics/paper");
    playTextSound();
}

void CreditsDeInit(void)
{
    pd->graphics->freeBitmap(Background);
    stopTextSound();
}

void Credits(void)
{
    int* Tekst = "Puzzle Land is made by Willems Davy\nGraphics made using gimp\nSprites by Yann R. Fernandez\nMusic by MusMus:\nhttps://musmus.main.jp\n\nPuzzle Land is a remake of\nDaedalian opus for gameboy by\nVic Tokai Inc. 1990";

    if (GameState == GSCreditsInit)
    {
        CreditsInit();
        GameState -= GSInitDiff;
    }

    if (((currButtons & kButtonA) && (!(prevButtons & kButtonA))) ||
        ((currButtons & kButtonB) && (!(prevButtons & kButtonB))))
        GameState = GSTitleScreenInit;

    if (CreditsNrOfChars < strlen(Tekst))
    {
        CreditsNrOfChars++;
    }
    else
        stopTextSound();

    pd->graphics->drawBitmap(Background, 0, 0, kBitmapUnflipped);
    pd->graphics->pushContext(NULL);
    pd->graphics->setFont(Ash);
    pd->graphics->drawText("CREDITS", strlen("CREDITS"), kASCIIEncoding, WINDOW_WIDTH / 2 - 32, 20);
    pd->graphics->drawText(Tekst, CreditsNrOfChars, kASCIIEncoding, 30, 40);
    pd->graphics->popContext();

    if (GameState != GSCredits)
        CreditsDeInit();
}
