/* *****************************************************************************
*  games/sokoban/src/Credits.c                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original Credits.c - simplified since `LevelPackFile` is        *
*  always Loaded now (one baked-in pack, see Common.h's own header comment),   *
*  the `!LevelPackFile->Loaded` branch is unreachable and dropped.             *
*  `pd->system->formatString(...)` -> manual `strcpy`/`strcat` +               *
*  `LevelPackFile->author` appended directly (already a real int-array, no     *
*  conversion needed).                                                       *
***************************************************************************** */

int[300] CreditsTekst;

void CreditsInit()
{
    SelectMusic(musTitle);
    strcpy(CreditsTekst, "Playdoban was created by Willems Davy\nWillems Soft 2006-2025.\nHttps://joyrider3774.itch.io\n\nLevelpack ");
    strcat(CreditsTekst, LevelPackDisplayNames[SelectedLevelPack]);
    strcat(CreditsTekst, "\ncreated by ");
    strcat(CreditsTekst, LevelPackFile->author);
}

void Credits()
{

    if (GameState == GSCreditsInit)
    {
        CreditsInit();
        GameState = GSCredits;
    }

    if ((currButtons & kButtonA) && !(prevButtons & kButtonA) ||
        (currButtons & kButtonB) && !(prevButtons & kButtonB))
    {
        playMenuBackSound();
        GameState = GSTitleScreenInit;
    }
    pd->graphics->drawBitmap(IMGTitleScreen, 0, 0, kBitmapUnflipped);
    pd->graphics->fillRect(40 * UI_WIDTH_SCALE, 70 * UI_HEIGHT_SCALE, 240 * UI_WIDTH_SCALE, 100 * UI_HEIGHT_SCALE, kColorWhite);
    pd->graphics->drawRect(40 * UI_WIDTH_SCALE, 70 * UI_HEIGHT_SCALE, 240 * UI_WIDTH_SCALE, 100 * UI_HEIGHT_SCALE, kColorBlack);
    pd->graphics->drawRect(41 * UI_WIDTH_SCALE, 71.5 * UI_HEIGHT_SCALE, 238 * UI_WIDTH_SCALE, 97.5 * UI_HEIGHT_SCALE, kColorBlack);

    drawText(font,CreditsTekst,strlen(CreditsTekst), kASCIIEncoding, 45*UI_WIDTH_SCALE,75*UI_HEIGHT_SCALE);

    printTitleInfo();
}
