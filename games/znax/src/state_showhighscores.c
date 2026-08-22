/* *****************************************************************************
*  games/znax/src/state_showhighscores.c                                      *
*  --------------------------------------------------------------------------- *
*  Port of the original state_showhighscores.c. `pd->system->formatString(...)` *
*  (doesn't exist on this platform at all) -> a literal string directly (for  *
*  the plain `"%s"` cases, which need no actual formatting), or              *
*  `gamefuncs.c`'s `formatSpacePad2()`/`formatZeroPad7()` helpers plus manual  *
*  `strcpy`/`strcat` for the real `"%2d.%s"`/`"%07ld"` cases.                 *
***************************************************************************** */

int ScoreType;

void ShowHighScoresInit()
{
    ScoreType = GameType;
}

void ShowHighScores()
{
    if (GameState == GSShowHighScoresInit)
    {
        ShowHighScoresInit();
        GameState = GSShowHighScores;
    }

    LCDColor TextColor = kColorBlack;
    int Teller = 0;
    int[32] num;
    int[64] Text;
    if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
    {

        if (ScoreType == Fixed)
        {
            playMenuAcknowlege();
            ScoreType = Relative;
        }
        else
        {
            playMenuBackSound();
            GameState = GSTitleScreenInit;
        }
    }
    if ((currButtons & kButtonB) && !(prevButtons & kButtonB))
    {
        playMenuBackSound();
        GameState = GSTitleScreenInit;
    }
    pd->graphics->drawBitmap(IMG_highscores, 0, 0, kBitmapUnflipped);
    switch(ScoreType)
    {
        case Fixed :
            strcpy(Text, "Fixed Timer");
            break;
        case Relative :
            strcpy(Text, "Relative Timer");
            break;
    }

    int tw = pd->graphics->getTextWidth(font, Text, strlen(Text), kASCIIEncoding, 0);
    drawTextColor(true,NULL, font, Text, strlen(Text),kASCIIEncoding,(WINDOW_WIDTH - tw) >> 1,227,TextColor, false);

    for(Teller = 0;Teller<10;Teller++)
    {
        formatSpacePad2(Teller+1, num);
        strcpy(Text, num);
        strcat(Text, ".");
        strcat(Text, saveData.HighScores[ScoreType][Teller].PName);
        drawTextColor(true, NULL, font, Text, strlen(Text), kASCIIEncoding, 50,66+Teller*16, TextColor, false);

        formatZeroPad7(saveData.HighScores[ScoreType][Teller].PScore, num);
        drawTextColor(true, NULL, font, num, strlen(num), kASCIIEncoding, 220, 66 + Teller * 16, TextColor, false);
    }
}
