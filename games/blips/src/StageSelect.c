/* *****************************************************************************
*  games/blips/src/StageSelect.c                                              *
*  --------------------------------------------------------------------------- *
*  Port of the original StageSelect.c, cut down hard along with the level-     *
*  editor/dynamic-pack cuts (see Common.h's own header comment):               *
*   - Every level-load call site originally tried a per-pack `._lev` override  *
*     directory, a legacy `levelpacks/<pack>/` directory, and finally the       *
*     in-memory `LevelPackFile` - because only a level EDITOR could ever have   *
*     created the first two, and none of that exists any more, every one of     *
*     those chains collapses to just `CWorldParts_LoadFromLevels()`             *
*     (CWorldParts.c, loads directly from Levels.h's baked binary levels).      *
*   - `LevelEditorMode`/`CreateNewLevel`/`DeleteLevel` (the editor's own menu    *
*     items) are gone, along with the bottom per-level title/author info bar    *
*     (`LevelPackFile->LevelsMeta[...]`-driven - no such metadata exists for     *
*     the baked binary levels, see GameFuncs.c's own header comment for the      *
*     `printTitleInfo` side of this same scope decision).                       *
*   - `pd->system->formatString(...)` -> manual `strcpy`/`strcat`/`appendInt`,   *
*     `PackDisplayNames[SelectedLevelPack]` (Levels.h) in place of `%s`.         *
*  `Tekst` is `int[300]` (not upstream's `char[]`, and not undersized) -        *
*  matches this project's own established buffer-overflow lesson (see           *
*  games/sokoban's own StageSelect.c header comment for the real, user-          *
*  reported "CPU halted" crash this exact class of undersized buffer caused     *
*  there - sized generously here from the start instead of found the hard way). *
***************************************************************************** */

void StageSelectInit( void )
{
    setCrankMoveThreshold( 90 );
    if (SelectedLevel > 0)
        CWorldParts_LoadFromLevels( WorldParts, SelectedLevelPack, SelectedLevel );
    else
        CWorldParts_RemoveAll( WorldParts );
}

void StageSelect( void )
{
    int[300] Tekst;
    if (GameState == GSStageSelectInit)
    {
        StageSelectInit();
        GameState = GSStageSelect;
    }
    int CrankMove = crankUpdate();
    int id = -1;
    bool response = false;
    if (!AskingQuestion)
    {
        pd->graphics->drawBitmap( IMGBackground, 0, 0, kBitmapUnflipped );
        if (SelectedLevel > 0)
            CWorldParts_Draw( WorldParts );

        pd->graphics->fillRect( 0, 0, 320 * UI_WIDTH_SCALE, 16 * UI_HEIGHT_SCALE, kColorWhite );
        pd->graphics->drawRect( 0, -1 * UI_HEIGHT_SCALE, 320 * UI_WIDTH_SCALE, 17 * UI_HEIGHT_SCALE, kColorBlack );

        strcpy( Tekst, "Level Pack: " );
        strcat( Tekst, PackDisplayNames[SelectedLevelPack] );
        strcat( Tekst, " Level:" );
        appendInt( Tekst, SelectedLevel );
        strcat( Tekst, "/" );
        appendInt( Tekst, InstalledLevels );
        if (SelectedLevel <= UnlockedLevels)
            strcat( Tekst, " - A:Play" );
        else
            strcat( Tekst, " - Locked!" );
        drawText( font, Tekst, strlen(Tekst), kASCIIEncoding, 2*UI_WIDTH_SCALE, 1*UI_HEIGHT_SCALE );

        if ((currButtons & kButtonB) && !(prevButtons & kButtonB))
        {
            GameState = GSTitleScreenInit;
            playMenuBackSound();
            CWorldParts_RemoveAll( WorldParts );
        }

        if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
        {
            playMenuSelectSound();
            if (SelectedLevel <= UnlockedLevels)
                GameState = GSGameInit;
            else
            {
                strcpy( Tekst, "This Level Hasn't been unlocked yet!\nDo you want to play the last unlocked\nlevel " );
                appendInt( Tekst, UnlockedLevels );
                strcat( Tekst, "/" );
                appendInt( Tekst, InstalledLevels );
                strcat( Tekst, "\n\nPress (A) to Play (B) to Cancel" );
                AskQuestion( IDLevelNotUnlocked, Tekst );
            }
        }

        if (CrankMove == CRANKMOVELEFT)
        {
            if (SelectedLevel != 1)
            {
                playMenuSound();
                SelectedLevel -= 5;
                if (SelectedLevel < 1)
                    SelectedLevel = 1;
                CWorldParts_LoadFromLevels( WorldParts, SelectedLevelPack, SelectedLevel );
            }
        }

        if (CrankMove == CRANKMOVERIGHT)
        {
            if (SelectedLevel != InstalledLevels)
            {
                SelectedLevel += 5;
                playMenuSound();
                if (SelectedLevel > InstalledLevels)
                    SelectedLevel = InstalledLevels;
                CWorldParts_LoadFromLevels( WorldParts, SelectedLevelPack, SelectedLevel );
            }
        }

        if (currButtons & kButtonLeft)
        {
            if (!(prevButtons & kButtonLeft))
                frameLeftStart = framecount;
            if ((framecount - frameLeftStart) % MenuUpdateTicks == 0)
            {
                if (SelectedLevel != 1)
                {
                    playMenuSound();
                    SelectedLevel--;
                    if (SelectedLevel < 1)
                        SelectedLevel = 1;
                    CWorldParts_LoadFromLevels( WorldParts, SelectedLevelPack, SelectedLevel );
                }
            }
        }

        if (currButtons & kButtonRight)
        {
            if (!(prevButtons & kButtonRight))
                frameRightStart = framecount;
            if ((framecount - frameRightStart) % MenuUpdateTicks == 0)
            {
                if (SelectedLevel != InstalledLevels)
                {
                    SelectedLevel++;
                    playMenuSound();
                    if (SelectedLevel > InstalledLevels)
                        SelectedLevel = InstalledLevels;
                    CWorldParts_LoadFromLevels( WorldParts, SelectedLevelPack, SelectedLevel );
                }
            }
        }
    }
    else
    {
        if (AskQuestionUpdate( &id, &response, false ))
        {
            if (id == IDLevelNotUnlocked)
            {
                if (response)
                {
                    SelectedLevel = UnlockedLevels;
                    CWorldParts_LoadFromLevels( WorldParts, SelectedLevelPack, SelectedLevel );
                    GameState = GSGameInit;
                }
            }
        }
    }
}
