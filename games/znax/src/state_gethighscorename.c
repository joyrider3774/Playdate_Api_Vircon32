/* *****************************************************************************
*  games/znax/src/state_gethighscorename.c                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original state_gethighscorename.c. `char`->`int` throughout     *
*  (strings are int-arrays project-wide). `pd->system->formatString(...)`      *
*  (doesn't exist here) -> `gamefuncs.c`'s `formatSpacePad2()`/                *
*  `formatZeroPad7()` helpers plus manual `strcpy`/`strcat` (same pattern as   *
*  state_showhighscores.c), so every `pd->system->realloc(Msg, 0)` call that   *
*  used to free the formatString-allocated buffer is simply dropped - there's  *
*  no heap buffer to free anymore, just a stack array. `(LCDColor)kColorGrey`  *
*  (an implicit array-decay-then-cast, `kColorGrey` being a global             *
*  `LCDPattern` = `int[8]`) needs the same explicit `&kColorGrey[0]` this      *
*  dialect has required everywhere else this idiom shows up (see              *
*  Pd_helperfuncs.c's own header comment).                                    *
***************************************************************************** */

int[MAXLENHISCORENAME+1] Name;
bool NameEnd=false,NameSubmitChanges=false;
int NameMaxSelection=0, NameSelection = 0,asci=97;
int ScorePlace;

void GetHighScoreNameInit()
{
    ScorePlace = -1;
    for(int Teller1 =0;Teller1<10;Teller1++)
    {
        if(saveData.HighScores[GameType][Teller1].PScore < Score)
        {
            ScorePlace = Teller1;
            break;
        }
    }

    if (ScorePlace == -1)
    {
        GameState = GSShowHighScoresInit;
        return;
    }
    NameEnd=false;
    NameSubmitChanges=false;
    NameMaxSelection=0;
    NameSelection = 0;
    asci=97;
    memset(Name, 0, MAXLENHISCORENAME+1);
    NameMaxSelection = 0;
    Name[NameMaxSelection]=chr(asci);
}

void GetHighScoreName()
{
    int[21] NameIn;
    if(GameState == GSGetHighScoreNameInit)
    {
        GetHighScoreNameInit();
        if(GameState == GSShowHighScoresInit)
            return;
        GameState = GSGetHighScoreName;
    }

    if ((currButtons & kButtonLeft) && !(prevButtons & kButtonLeft))
    {
        if (NameSelection > 0)
        {   NameSelection--;
            asci = ord(Name[NameSelection]);
            playMenuBackSound();
        }
    }
    if ((currButtons & kButtonRight) && !(prevButtons & kButtonRight))
    {
        if (NameSelection < MAXLENHISCORENAME)
        {
            NameSelection++;
            if (NameSelection > NameMaxSelection)
            {
                Name[NameSelection] = chr(97);
                Name[NameSelection+1] = 0; // real dialect NUL - '\0' silently parses as the character '0' (ASCII 48) on this platform, not a null terminator (see CLAUDE.md/waternet's savestate.c for the same trap); using it here made a stray '0' visibly appear right after the newly-added letter every time Right extended the name
                NameMaxSelection=NameSelection;
            }
            asci = ord(Name[NameSelection]);
            playMenuSelectSound();
        }
    }
    if ((currButtons & kButtonUp) && !(prevButtons & kButtonUp))
    {
        asci++;
        if (asci==123)
        {
            asci=32;
        }
        if (asci==33)
        {
            asci=48;
        }
        if (asci==58)
        {
            asci=97;
        }
        Name[NameSelection] = chr(asci);
    }
    if ((currButtons & kButtonDown) && !(prevButtons & kButtonDown))
    {
        asci--;
        if(asci==96)
        {
            asci=57;
        }
        if(asci==47)
        {
            asci=32;
        }
        if(asci==31)
        {
            asci=122;
        }
        Name[NameSelection] = chr(asci);
    }
    if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
    {
        playMenuAcknowlege();
        NameEnd = true;
        NameSubmitChanges=true;
    }
    if ((currButtons & kButtonB) && !(prevButtons & kButtonB))
    {
        playMenuBackSound();
        NameEnd=true;
        NameSubmitChanges=false;
    }
    pd->graphics->drawBitmap(IMG_highscores, 0, 0, kBitmapUnflipped);
    int[64] Msg;
    int[32] num;
    for(int Teller = 0;Teller<9;Teller++)
    {
        if(Teller < ScorePlace)
        {
            formatSpacePad2(Teller+1, num);
            strcpy(Msg, num);
            strcat(Msg, ".");
            strcat(Msg, saveData.HighScores[GameType][Teller].PName);
            drawTextColor(true, NULL, font,Msg,strlen(Msg),kASCIIEncoding, 50,66+Teller*16,kColorBlack, false);
            formatZeroPad7(saveData.HighScores[GameType][Teller].PScore, num);
            drawTextColor(true, NULL, font, num, strlen(num), kASCIIEncoding, 220, 66 + Teller * 16, kColorBlack, false);
        }
        else
        {
            formatSpacePad2(Teller+2, num);
            strcpy(Msg, num);
            strcat(Msg, ".");
            strcat(Msg, saveData.HighScores[GameType][Teller].PName);
            drawTextColor(true, NULL, font, Msg, strlen(Msg), kASCIIEncoding, 50, 66 + (Teller +1)* 16, kColorBlack, false);
            formatZeroPad7(saveData.HighScores[GameType][Teller].PScore, num);
            drawTextColor(true, NULL, font, num, strlen(num), kASCIIEncoding, 220, 66 + (Teller + 1) * 16, kColorBlack, false);
        }
    }
    formatSpacePad2(ScorePlace+1, num);
    strcpy(Msg, num);
    strcat(Msg, ".");
    strcat(Msg, Name);
    drawTextColor(true, NULL, font, Msg, strlen(Msg), kASCIIEncoding, 50, 66 + ScorePlace * 16, (LCDColor)&kColorGrey[0], false);
    formatZeroPad7(Score, num);
    drawTextColor(true, NULL, font, num, strlen(num), kASCIIEncoding, 220, 66 + ScorePlace * 16, (LCDColor)&kColorGrey[0], false);

    int[64] Tekst;
    strcpy(Tekst, "USE UP,DOWN,LEFT,RIGHT A=Ok B=Cancel");
    int tw = pd->graphics->getTextWidth(font, Tekst, strlen(Tekst), kASCIIEncoding, 0);
    drawTextColor(true, NULL, font, Tekst, strlen(Tekst), kASCIIEncoding, (WINDOW_WIDTH - tw) >> 1, 227, kColorBlack, false);

    if(NameEnd)
    {
        GameState = GSShowHighScoresInit;
    }

    if(GameState != GSGetHighScoreName)
    {
        Name[NameMaxSelection+1] = 0; // real NUL, not '\0' - see the Right-button handler's own comment above for why
        while ((Name[0] == ' ') && (NameMaxSelection>-1))
        {
            for (int Teller=0;Teller<NameMaxSelection;Teller++)
                Name[Teller] = Name[Teller+1];
            NameMaxSelection--;
        }
        if (NameMaxSelection>-1)
            while ((Name[NameMaxSelection] == ' ') && (NameMaxSelection>0))
            {
                Name[NameMaxSelection] = 0; // real NUL, not '\0' - see above
                NameMaxSelection--;
            }

        memset(NameIn, 0, MAXLENHISCORENAME+1);
        if (!NameSubmitChanges)
        {
            strcpy(NameIn," ");
        }
        else
        {
            strcpy(NameIn,Name);
        }

        for(int Teller2=8;Teller2>=ScorePlace;Teller2--)
            saveData.HighScores[GameType][Teller2+1] = saveData.HighScores[GameType][Teller2];
        if((strcmp(NameIn," ") == 0))
            strcpy(saveData.HighScores[GameType][ScorePlace].PName,"player");
        else
            strcpy(saveData.HighScores[GameType][ScorePlace].PName,NameIn);
        saveData.HighScores[GameType][ScorePlace].PScore = Score;
        SaveHighScores();
    }
}
