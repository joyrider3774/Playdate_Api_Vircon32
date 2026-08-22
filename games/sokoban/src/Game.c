/* *****************************************************************************
*  games/sokoban/src/Game.c                                                   *
*  --------------------------------------------------------------------------- *
*  Port of the original Game.c, cut down along with the level-editor cuts     *
*  (see Common.h's own header comment): dropped every `LevelEditorMode`        *
*  branch (`ReturnToLevelEditor`, the `IDSolvedLevelLevelEditorMode` question,  *
*  the `StageReload`-from-`sokoban_temp.lev` path in `GameInit`), and          *
*  `ShowGameInfo`'s "legacy on-disk pack, no `LevelPackFile->author`" fallback  *
*  branch (`LevelPackFile` is always Loaded now). `IDRestartLevel`'s response   *
*  handler collapses to the one real fallback every level-load call site       *
*  already collapsed to (`CWorldParts_LoadFromLevelPackFile`, see              *
*  StageSelect.c's own header comment for why). `pd->system->formatString(...)` *
*  -> manual `strcpy`/`strcat`/`appendInt` throughout.                        *
***************************************************************************** */

int buttonIgnoreFramesGame = 25;

CWorldPart *Player;

bool StageDone()
{
    int Teller,FilledSpots=0,Spots=0;
    for (Teller=0;Teller<WorldParts->ItemCount;Teller++)
        if (WorldParts->Items[Teller]->Type == IDBox)
        {
            if (WorldParts->Items[Teller]->AnimPhase == 1)
                FilledSpots++;
        }
        else
            if (WorldParts->Items[Teller]->Type == IDSpot)
                Spots++;
    if (FilledSpots >= Spots)
        return true;
    else
        return false;
}

void RestartLevel()
{
    if (!AskingQuestion)
    {
        playMenuSelectSound();
        pd->graphics->drawBitmap(IMGBackground, 0, 0, kBitmapUnflipped);
        CWorldParts_Draw(WorldParts);
        AskQuestion(IDRestartLevel, "You are about to restart this level\nAre you sure you want to restart?\n\nPress (A) to Restart (B) to Cancel");
    }
}

void ShowGameInfo()
{
    if (!AskingQuestion)
    {
        int[500] Msg;
        playMenuSelectSound();
        pd->graphics->drawBitmap(IMGBackground, 0, 0, kBitmapUnflipped);
        CWorldParts_Draw(WorldParts);
        strcpy(Msg, "Level Pack: ");
        strcat(Msg, LevelPackDisplayNames[SelectedLevelPack]);
        strcat(Msg, "\nLevel: ");
        appendInt(Msg, SelectedLevel);
        strcat(Msg, "/");
        appendInt(Msg, InstalledLevels);
        strcat(Msg, " - Moves: ");
        appendInt(Msg, WorldParts->Moves);
        strcat(Msg, " - Pushes: ");
        appendInt(Msg, WorldParts->Pushes);
        strcat(Msg, "\nAuthor: ");
        if (strlen(LevelPackFile->LevelsMeta[SelectedLevel - 1].author) > 0)
            strcat(Msg, LevelPackFile->LevelsMeta[SelectedLevel - 1].author);
        else
            strcat(Msg, LevelPackFile->author);
        if (strlen(LevelPackFile->LevelsMeta[SelectedLevel - 1].comments) > 0)
        {
            strcat(Msg, "\nComments: ");
            strcat(Msg, LevelPackFile->LevelsMeta[SelectedLevel - 1].comments);
        }
        AskQuestion(IDLevelInfo, Msg);
    }
}

void GameInit()
{
    int Teller;
    SelectMusic(musGame1 + (rand() % 3));
    CreateGameMenuItems();
    Player=NULL;
    for (Teller=0;Teller<WorldParts->ItemCount;Teller++)
    {
        if (WorldParts->Items[Teller]->Type == IDPlayer)
        {
            Player = WorldParts->Items[Teller];
            break;
        }
    }
    //should never happen
    if(!Player)
    {
        Player = CWorldPart_Create(0,0, true, IDPlayer);
        CWorldParts_Add(WorldParts,Player);
    }

}

void Game()
{
    int Teller;
    int[500] Msg;
    if(GameState == GSGameInit)
    {
        GameInit();
        GameState = GSGame;
    }
    bool response = false;
    int id = -1;
    if(!AskingQuestion)
    {
        if (!Player->IsMoving && (WorldParts->Moves >0) && StageDone())
        {
            playLevelDoneSound();
            if (SelectedLevel == UnlockedLevels)
            {
                if ( UnlockedLevels < InstalledLevels)
                {
                    strcpy(Msg, "Congratulations !\nYou Succesfully Solved Level ");
                    appendInt(Msg, SelectedLevel);
                    strcat(Msg, "/");
                    appendInt(Msg, InstalledLevels);
                    strcat(Msg, " in\n");
                    appendInt(Msg, WorldParts->Moves);
                    strcat(Msg, " moves and ");
                    appendInt(Msg, WorldParts->Pushes);
                    strcat(Msg, " pushes\nThe next level has now been unlocked!\n\nPress (A) to continue");
                    AskQuestion(IDSolvedLevelNextUnlocked, Msg);
                }
                else
                {
                    strcpy(Msg, "Congratulations !\nYou Succesfully Solved Level ");
                    appendInt(Msg, SelectedLevel);
                    strcat(Msg, "/");
                    appendInt(Msg, InstalledLevels);
                    strcat(Msg, " in\n");
                    appendInt(Msg, WorldParts->Moves);
                    strcat(Msg, " moves and ");
                    appendInt(Msg, WorldParts->Pushes);
                    strcat(Msg, " pushes\nlevelpack ");
                    strcat(Msg, LevelPackDisplayNames[SelectedLevelPack]);
                    strcat(Msg, "\nis now finished, congratulations!\n\nPress (A) to continue");
                    AskQuestion(IDSolvedLastLevel, Msg);
                }
            }
            else
            {
                strcpy(Msg, "Congratulations !\nYou Succesfully Solved Level ");
                appendInt(Msg, SelectedLevel);
                strcat(Msg, "/");
                appendInt(Msg, InstalledLevels);
                strcat(Msg, " in\n");
                appendInt(Msg, WorldParts->Moves);
                strcat(Msg, " moves and ");
                appendInt(Msg, WorldParts->Pushes);
                strcat(Msg, " pushes\n\n\nPress (A) to continue");
                AskQuestion(IDSolvedEarlierLevel, Msg);
            }
        }

        if((currButtons & kButtonB) && !(prevButtons & kButtonB))
        {
            GameState = GSStageSelectInit;
            playMenuBackSound();
        }

        if (!Player->IsMoving)
        {
            if ((buttonIgnoreFramesGame <= 0) && (currButtons & kButtonA))
            {
                CWorldParts_HistoryGoBack(WorldParts);
            }
            else
                buttonIgnoreFramesGame--;

            if (!(currButtons & kButtonA) && (currButtons & kButtonRight))
            {
                if (CWorldPart_CanMoveTo(Player, Player->PlayFieldX + 1, Player->PlayFieldY))
                {
                    CWorldParts_HistoryAdd(WorldParts);
                }
                buttonIgnoreFramesGame = 0;
                CWorldPart_MoveTo(Player, Player->PlayFieldX + 1, Player->PlayFieldY, false);
            }
            else
            {
                if (!(currButtons & kButtonA) && (currButtons & kButtonLeft))
                {
                    if (CWorldPart_CanMoveTo(Player, Player->PlayFieldX - 1, Player->PlayFieldY))
                    {
                        CWorldParts_HistoryAdd(WorldParts);
                    }
                    buttonIgnoreFramesGame = 0;
                    CWorldPart_MoveTo(Player, Player->PlayFieldX - 1, Player->PlayFieldY, false);
                }
                else
                {
                    if (!(currButtons & kButtonA) && (currButtons & kButtonUp))
                    {
                        if (CWorldPart_CanMoveTo(Player, Player->PlayFieldX, Player->PlayFieldY - 1))
                        {
                            CWorldParts_HistoryAdd(WorldParts);
                        }
                        buttonIgnoreFramesGame = 0;
                        CWorldPart_MoveTo(Player, Player->PlayFieldX, Player->PlayFieldY - 1, false);
                    }
                    else
                    {
                        if (!(currButtons & kButtonA) && (currButtons & kButtonDown))
                        {
                            if (CWorldPart_CanMoveTo(Player, Player->PlayFieldX, Player->PlayFieldY + 1))
                            {
                                CWorldParts_HistoryAdd(WorldParts);
                            }
                            buttonIgnoreFramesGame = 0;
                            CWorldPart_MoveTo(Player, Player->PlayFieldX, Player->PlayFieldY + 1, false);
                        }
                    }
                }
            }
        }



        if(!AskingQuestion)
        {
            pd->graphics->drawBitmap(IMGBackground,0,0,kBitmapUnflipped);
            CWorldParts_Move(WorldParts);
            CWorldParts_Draw(WorldParts);
        }
    }
    else
    {
        if(AskQuestionUpdate(&id, &response, false))
        {
            if (id == IDLevelInfo)
            {
                buttonIgnoreFramesGame = 25;
            }

            if(id == IDSolvedLevelNextUnlocked)
            {
                UnlockedLevels++;
                SelectedLevel++;
                SaveUnlockData();
                GameState = GSStageSelectInit;
            }

            if(id == IDSolvedLastLevel)
            {
                GameState = GSTitleScreenInit;
            }

            if (id == IDSolvedEarlierLevel)
            {
                GameState = GSStageSelectInit;
            }

            if (id == IDRestartLevel)
            {
                if(response)
                {
                    CWorldParts_LoadFromLevelPackFile(WorldParts, LevelPackFile, SelectedLevel, true);
                    Player = NULL;
                    for (Teller = 0; Teller < WorldParts->ItemCount; Teller++)
                    {
                        if (WorldParts->Items[Teller]->Type == IDPlayer)
                        {
                            Player = WorldParts->Items[Teller];
                            break;
                        }
                    }

                    //should never happen
                    if (!Player)
                    {
                        Player = CWorldPart_Create(0, 0, true, IDPlayer);
                        CWorldParts_Add(WorldParts, Player);
                    }
                }
            }
        }
    }

    if (GameState != GSGame)
    {
        DestroyMenuItems();
    }
}
