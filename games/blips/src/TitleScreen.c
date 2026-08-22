/* *****************************************************************************
*  games/blips/src/TitleScreen.c                                              *
*  --------------------------------------------------------------------------- *
*  Port of the original TitleScreen.c, cut down to a 5-item menu (Play/        *
*  <pack name, left-right or A on it to switch>/Options/Instructions/Credits)  *
*  along with the level-editor cut (see Common.h's own header comment) -       *
*  upstream's menu was "Play Selected LevelPack\nLevel Editor\n<packname>\n    *
*  Options\nInstructions\nCredits" (6 items); with no editor, the "Level       *
*  Editor" item has nothing left to do and is dropped, but the pack-switching   *
*  row is very much still real - all 4 baked-in packs are browsable exactly    *
*  like upstream's own dynamic pack list, just indexing into Levels.h's fixed   *
*  arrays instead of scanning a directory. `pd->system->formatString(...)`     *
*  -> manual `strcpy`/`strcat`, using `PackDisplayNames[SelectedLevelPack]`     *
*  (Levels.h, already a real int-array) in place of the `%s` substitution.     *
***************************************************************************** */

void TitleScreenInit( void )
{
    setCrankMoveThreshold( 180 );
    Selection = 1;
    SelectMusic( musTitle );
}


void TitleScreen( void )
{
    int Teller;
    int[150] Tekst;

    if (GameState == GSTitleScreenInit)
    {
        TitleScreenInit();
        GameState = GSTitleScreen;
    }
    int CrankMove = crankUpdate();
    int id = -1;
    bool response = false;
    if (!AskingQuestion)
    {
        pd->graphics->drawBitmap( IMGTitleScreen, 0, 0, kBitmapUnflipped );
        printTitleInfo();

        pd->graphics->fillRect( 40*UI_WIDTH_SCALE, 62*UI_HEIGHT_SCALE, 240*UI_WIDTH_SCALE, 116*UI_HEIGHT_SCALE, kColorWhite );
        pd->graphics->drawRect( 40*UI_WIDTH_SCALE, 62*UI_HEIGHT_SCALE, 240*UI_WIDTH_SCALE, 116*UI_HEIGHT_SCALE, kColorBlack );
        pd->graphics->drawRect( 42*UI_WIDTH_SCALE, 64*UI_HEIGHT_SCALE, 236*UI_WIDTH_SCALE, 112*UI_HEIGHT_SCALE, kColorBlack );

        strcpy( Tekst, "Play\n" );
        strcat( Tekst, PackDisplayNames[SelectedLevelPack] );
        strcat( Tekst, "\nOptions\nInstructions\nCredits" );
        drawText( BigFont, Tekst, strlen(Tekst), kASCIIEncoding, 70*UI_WIDTH_SCALE, 69*UI_HEIGHT_SCALE );

        if (Selection > 1)
        {
            strcpy( Tekst, " \n" );
            for (Teller = 2; Teller < Selection; Teller++)
                strcat( Tekst, "\n" );
            strcat( Tekst, ">>" );
        }
        else
            strcpy( Tekst, ">>" );
        drawText( BigFont, Tekst, strlen(Tekst), kASCIIEncoding, 45*UI_WIDTH_SCALE, 69*UI_HEIGHT_SCALE );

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
                    SelectLevelPack( idx );
                    playMenuSound();
                    SaveSettings();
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
                    SelectLevelPack( idx );
                    playMenuSound();
                    SaveSettings();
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
                if (Selection < 5)
                {
                    Selection++;
                    playMenuSound();
                }
            }
        }

        if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
        {
            switch (Selection)
            {
                case 1:
                    SelectedLevel = UnlockedLevels;
                    GameState = GSStageSelectInit;
                    playMenuSelectSound();
                    break;
                case 2:
                {
                    int idx = SelectedLevelPack + 1;
                    if (idx > NUMLEVELPACKS - 1)
                        idx = 0;
                    SelectLevelPack( idx );
                    playMenuSound();
                    SaveSettings();
                    break;
                }
                case 3:
                    GameState = GSOptionsInit;
                    playMenuSelectSound();
                    break;
                case 4:
                    GameState = GSInstructionsInit;
                    playMenuSelectSound();
                    break;
                case 5:
                    GameState = GSCreditsInit;
                    playMenuSelectSound();
                    break;
            }
        }
    }
    AskQuestionUpdate( &id, &response, false );
}
