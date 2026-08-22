/* *****************************************************************************
*  games/sokoban/src/Titlescreen.c                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original Titlescreen.c, cut down to a 3-item menu (Play/        *
*  <pack name, left-right to switch>/Credits) along with the level-editor cut  *
*  (see Common.h's own header comment) - upstream's menu was "Play Selected    *
*  LevelPack\nLevel Editor\n<packname>\nCredits" (4 items); with no editor,    *
*  the "Level Editor" item has nothing left to do and is dropped, but the      *
*  pack-switching row is very much still real - all 19 baked-in packs are      *
*  browsable exactly like upstream's own dynamic pack list, just indexing      *
*  into `leveldata.h`'s fixed arrays instead of scanning a directory.          *
*  `LevelPackFile` is (re)loaded via `SelectLevelPack()` (GameFuncs.c)         *
*  whenever the selected pack actually changes, not on every title-screen      *
*  visit - `TitleScreenInit()` no longer needs to reload it. `pd->system->     *
*  formatString(...)` -> manual `strcpy`/`strcat`, using                      *
*  `LevelPackDisplayNames[SelectedLevelPack]` (already a real int-array, no    *
*  conversion needed) in place of the `%s` substitution.                      *
***************************************************************************** */

void TitleScreenInit()
{
    setCrankMoveThreshold(180);
    Selection = 1;
    SelectMusic(musTitle);
}


void TitleScreen()
{
    int Teller;
    int[100] Tekst;


    if (GameState == GSTitleScreenInit)
    {
        TitleScreenInit();
        GameState = GSTitleScreen;
    }
    int CrankMove = crankUpdate();
    int id = -1;
    bool response = false;
    if(!AskingQuestion)
    {
        pd->graphics->drawBitmap(IMGTitleScreen,0,0,kBitmapUnflipped);
        printTitleInfo();

        pd->graphics->fillRect(40*UI_WIDTH_SCALE,70*UI_HEIGHT_SCALE,240*UI_WIDTH_SCALE,100*UI_HEIGHT_SCALE,kColorWhite);
        pd->graphics->drawRect(40*UI_WIDTH_SCALE,70*UI_HEIGHT_SCALE,240*UI_WIDTH_SCALE,100*UI_HEIGHT_SCALE,kColorBlack);
        pd->graphics->drawRect(42*UI_WIDTH_SCALE,72*UI_HEIGHT_SCALE,237*UI_WIDTH_SCALE,97*UI_HEIGHT_SCALE,kColorBlack);
        strcpy(Tekst, "Play\n");
        strcat(Tekst, LevelPackDisplayNames[SelectedLevelPack]);
        strcat(Tekst, "\nCredits");
        drawText(BigFont,Tekst,strlen(Tekst),kASCIIEncoding,70*UI_WIDTH_SCALE,77*UI_HEIGHT_SCALE);

        if (Selection > 1)
        {
            strcpy(Tekst,"\n");
            for(Teller=2;Teller<Selection;Teller++)
                strcat(Tekst,"\n");
            strcat(Tekst,">>");
        }
        else
            strcpy(Tekst,">>");
        drawText(BigFont, Tekst, strlen(Tekst), kASCIIEncoding, 45*UI_WIDTH_SCALE,77*UI_HEIGHT_SCALE);

        if (currButtons & kButtonLeft)
        {
            if (!(prevButtons & kButtonLeft))
                frameLeftStart = framecount;
            if ((framecount - frameLeftStart) % MenuUpdateTicks == 0)
            {
                if (Selection == 2)
                {
                    int idx = SelectedLevelPack - 1;
                    if (idx < 0)
                        idx = NUMLEVELPACKS - 1;
                    SelectLevelPack(idx);
                    playMenuSound();
                }
            }
        }

        if (currButtons & kButtonRight)
        {
            if (!(prevButtons & kButtonRight))
                frameRightStart = framecount;
            if ((framecount - frameRightStart) % MenuUpdateTicks == 0)
            {
                if (Selection == 2)
                {
                    int idx = SelectedLevelPack + 1;
                    if (idx > NUMLEVELPACKS - 1)
                        idx = 0;
                    SelectLevelPack(idx);
                    playMenuSound();
                }
            }
        }

        if ((currButtons & kButtonUp) || (CrankMove == CRANKMOVELEFT))
        {
            if (!(prevButtons & kButtonUp) && !(CrankMove == CRANKMOVELEFT))
                frameUpStart = framecount;
            if (((framecount - frameUpStart) % MenuUpdateTicks == 0) || (CrankMove == CRANKMOVELEFT))
            {
                if (Selection > 1)
                {
                    Selection--;
                    playMenuSound();
                }
            }
        }

        if ((currButtons & kButtonDown) || (CrankMove == CRANKMOVERIGHT))
        {
            if (!(prevButtons & kButtonDown) && !(CrankMove == CRANKMOVERIGHT))
                frameDownStart = framecount;
            if (((framecount - frameDownStart) % MenuUpdateTicks == 0) || (CrankMove == CRANKMOVERIGHT))
            {
                if (Selection < 3)
                {
                    Selection++;
                    playMenuSound();
                }
            }
        }

        if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
        {
            switch(Selection)
            {
                case 1:
                    SelectedLevel=UnlockedLevels;
                    GameState=GSStageSelectInit;
                    playMenuSelectSound();
                    break;
                case 2:
                    {
                        int idx = SelectedLevelPack + 1;
                        if (idx > NUMLEVELPACKS - 1)
                            idx = 0;
                        SelectLevelPack(idx);
                        playMenuSelectSound();
                    }
                    break;
                case 3:
                    GameState=GSCreditsInit;
                    playMenuSelectSound();
                    break;
            }
        }

    }
    AskQuestionUpdate(&id, &response, false);
}
