/* *****************************************************************************
*  games/blips/src/Game.c                                                     *
*  --------------------------------------------------------------------------- *
*  Port of the original Game.c, trimmed along with the level-editor cut (see    *
*  Common.h's own header comment): the "return to level editor"/"blips_temp    *
*  .lev" reload branches (`LevelEditorMode`/`StageReload`) are gone -          *
*  restarting or retrying a level always reloads it straight from `Levels.h`'s  *
*  baked binary data via `CWorldParts_LoadFromLevels()`. `pd->system->          *
*  formatString(...)` -> manual `strcpy`/`strcat`/`appendInt` throughout        *
*  (no varargs on this platform at all).                                       *
***************************************************************************** */

int buttonIgnoreFramesGame = 25;
bool ResetViewPort = false;
bool ExplosionsFound = false;

bool StageDone( void )
{
    int Teller;
    for (Teller = 0; Teller < WorldParts->ItemCount; Teller++)
        if (WorldParts->Items[Teller]->Type == IDDiamond)
            return false;
    return true;
}

void RestartLevel( void )
{
    if (!AskingQuestion)
    {
        playMenuSelectSound();
        pd->graphics->drawBitmap( IMGBackground, 0, 0, kBitmapUnflipped );
        CWorldParts_Draw( WorldParts );
        AskQuestion( IDRestartLevel, "You are about to restart this level\nAre you sure you want to restart?\n\nPress (A) to Restart (B) to Cancel" );
    }
}

void GameInit( void )
{
    int Teller;
    buttonIgnoreFramesGame = 25;
    ResetViewPort = false;
    ExplosionsFound = false;
    CreateGameMenuItems();
    CWorldPart* Player = NULL;
    CWorldPart* Player2 = NULL;
    for (Teller = 0; Teller < WorldParts->ItemCount; Teller++)
    {
        if (WorldParts->Items[Teller]->Type == IDPlayer)
        {
            Player = WorldParts->Items[Teller];
            break;
        }

        if (WorldParts->Items[Teller]->Type == IDPlayer2)
            Player2 = WorldParts->Items[Teller];
    }
    // should never happen
    if (!Player && !Player2)
    {
        Player = CWorldPart_Create( 0, 0, IDPlayer );
        CWorldParts_Add( WorldParts, Player );
        CWorldParts_LimitVPLevel( WorldParts );
    }
}

void Game( void )
{
    int[500] Msg;
    if (GameState == GSGameInit)
    {
        GameInit();
        GameState = GSGame;
    }
    bool response = false;
    int id = -1;
    if (!AskingQuestion)
    {
        if (!WorldParts->Player->IsMoving && StageDone())
        {
            playLevelDoneSound();
            if (SelectedLevel == UnlockedLevels)
            {
                if (UnlockedLevels < InstalledLevels)
                {
                    strcpy( Msg, "Congratulations !\nYou Succesfully Solved Level " );
                    appendInt( Msg, SelectedLevel );
                    strcat( Msg, "/" );
                    appendInt( Msg, InstalledLevels );
                    strcat( Msg, "\nThe next level has now been unlocked!\n\nPress (A) to continue" );
                    AskQuestion( IDSolvedLevelNextUnlocked, Msg );
                }
                else
                {
                    strcpy( Msg, "Congratulations !\nYou Succesfully Solved Level " );
                    appendInt( Msg, SelectedLevel );
                    strcat( Msg, "/" );
                    appendInt( Msg, InstalledLevels );
                    strcat( Msg, "\nlevelpack " );
                    strcat( Msg, PackDisplayNames[SelectedLevelPack] );
                    strcat( Msg, "\nis now finished, try out another one!\n\nPress (A) to continue" );
                    AskQuestion( IDSolvedLastLevel, Msg );
                }
            }
            else
            {
                strcpy( Msg, "Congratulations !\nYou Succesfully Solved Level " );
                appendInt( Msg, SelectedLevel );
                strcat( Msg, "/" );
                appendInt( Msg, InstalledLevels );
                strcat( Msg, "\n\n\nPress (A) to continue" );
                AskQuestion( IDSolvedEarlierLevel, Msg );
            }
        }

        if ((currButtons & kButtonB) && !(prevButtons & kButtonB))
        {
            GameState = GSStageSelectInit;
            playMenuBackSound();
        }

        if (!WorldParts->Player->IsMoving && (((WorldParts->Player1) && !WorldParts->Player1->IsDeath) || ((WorldParts->Player2) && !WorldParts->Player2->IsDeath)))
        {
            if (!(prevButtons & kButtonA) && (currButtons & kButtonA))
            {
                CWorldParts_SwitchPlayers( WorldParts );
                buttonIgnoreFramesGame = 15;
            }
            if ((buttonIgnoreFramesGame <= 0) && (currButtons & kButtonA))
            {
                if (currButtons & kButtonLeft)
                    CViewPort_Move( WorldParts->ViewPort, -4, 0 );
                if (currButtons & kButtonRight)
                    CViewPort_Move( WorldParts->ViewPort, 4, 0 );
                if (currButtons & kButtonUp)
                    CViewPort_Move( WorldParts->ViewPort, 0, -4 );
                if (currButtons & kButtonDown)
                    CViewPort_Move( WorldParts->ViewPort, 0, 4 );
                ResetViewPort = true;
            }
            else
            {
                buttonIgnoreFramesGame--;
                if (ResetViewPort)
                {
                    CWorldParts_LimitVPLevel( WorldParts );
                    ResetViewPort = false;
                }
            }

            if (!(currButtons & kButtonA) && (((WorldParts->Player1) && !WorldParts->Player1->IsDeath) || ((WorldParts->Player2) && !WorldParts->Player2->IsDeath)) && (currButtons & kButtonRight))
            {
                buttonIgnoreFramesGame = 0;
                CWorldPart_MoveTo( WorldParts->Player, WorldParts->Player->PlayFieldX + 1, WorldParts->Player->PlayFieldY, false );
            }
            else if (!(currButtons & kButtonA) && (((WorldParts->Player1) && !WorldParts->Player1->IsDeath) || ((WorldParts->Player2) && !WorldParts->Player2->IsDeath)) && (currButtons & kButtonLeft))
            {
                buttonIgnoreFramesGame = 0;
                CWorldPart_MoveTo( WorldParts->Player, WorldParts->Player->PlayFieldX - 1, WorldParts->Player->PlayFieldY, false );
            }
            else if (!(currButtons & kButtonA) && (((WorldParts->Player1) && !WorldParts->Player1->IsDeath) || ((WorldParts->Player2) && !WorldParts->Player2->IsDeath)) && (currButtons & kButtonUp))
            {
                buttonIgnoreFramesGame = 0;
                CWorldPart_MoveTo( WorldParts->Player, WorldParts->Player->PlayFieldX, WorldParts->Player->PlayFieldY - 1, false );
            }
            else if (!(currButtons & kButtonA) && (((WorldParts->Player1) && !WorldParts->Player1->IsDeath) || ((WorldParts->Player2) && !WorldParts->Player2->IsDeath)) && (currButtons & kButtonDown))
            {
                buttonIgnoreFramesGame = 0;
                CWorldPart_MoveTo( WorldParts->Player, WorldParts->Player->PlayFieldX, WorldParts->Player->PlayFieldY + 1, false );
            }
        }

        if (!AskingQuestion)
        {
            pd->graphics->drawBitmap( IMGBackground, 0, 0, kBitmapUnflipped );
            CWorldParts_Move( WorldParts );
            CWorldParts_Draw( WorldParts );

            if (((WorldParts->Player1) && WorldParts->Player1->IsDeath) || ((WorldParts->Player2) && WorldParts->Player2->IsDeath))
            {
                ExplosionsFound = false;
                int teller;
                for (teller = 0; teller < WorldParts->ItemCount; teller++)
                {
                    if (WorldParts->Items[teller]->Type == IDExplosion)
                    {
                        ExplosionsFound = true;
                        break;
                    }
                }

                if (!ExplosionsFound)
                    AskQuestion( IDPlayerDied, "Too bad you died !\nDo you want to try again?\n\n(A) Try Again (B) Level Selector" );
            }
        }
    }
    else
    {
        if (AskQuestionUpdate( &id, &response, false ))
        {
            if (id == IDPlayerDied)
            {
                if (response)
                    CWorldParts_LoadFromLevels( WorldParts, SelectedLevelPack, SelectedLevel );
                else
                    GameState = GSStageSelectInit;
            }

            if (id == IDSolvedLevelNextUnlocked)
            {
                UnlockedLevels++;
                UnlockedLevelsPerPack[SelectedLevelPack] = UnlockedLevels;
                SelectedLevel++;
                SaveUnlockData();
                GameState = GSStageSelectInit;
            }

            if (id == IDSolvedLastLevel)
                GameState = GSTitleScreenInit;

            if (id == IDSolvedEarlierLevel)
                GameState = GSStageSelectInit;

            if (id == IDRestartLevel)
            {
                if (response)
                    CWorldParts_LoadFromLevels( WorldParts, SelectedLevelPack, SelectedLevel );
            }
        }
    }

    if (GameState != GSGame)
        DestroyMenuItems();
}
