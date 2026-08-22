/* *****************************************************************************
*  games/sokoban/src/StageSelect.c                                            *
*  --------------------------------------------------------------------------- *
*  Port of the original StageSelect.c, cut down hard along with the level-     *
*  editor/dynamic-pack cuts (see Common.h's own header comment):               *
*   - Every level-load call site originally tried THREE sources in order - a   *
*     per-pack `._lev` override directory, a legacy `levelpacks/<pack>/`       *
*     directory, and finally the in-memory `LevelPackFile` - because only a    *
*     level EDITOR could ever have created the first two, and none of that     *
*     exists anymore, every one of those chains collapses to just the third,   *
*     always-available fallback: `CWorldParts_LoadFromLevelPackFile()`.        *
*   - `LevelEditorMode` is always false now, so every `if(LevelEditorMode)`     *
*     branch (including `CreateNewLevel`/`DeleteLevel`'s own menu items,       *
*     Menus.c) is dead and removed; `SelectedLevel` never legitimately reaches  *
*     0 anymore either (0 meant "no level selected yet, showing the editor's    *
*     own Create-Level prompt").                                              *
*   - `pd->system->formatString(...)` -> manual `strcpy`/`strcat`/`appendInt`,  *
*     `LevelPackDisplayNames[SelectedLevelPack]` (leveldata.h) in place of the  *
*     `%s` substitution.                                                     *
*                                                                              *
*  **Real bug found and fixed (session 10, follow-up): `Tekst` was            *
*  `int[100]`, a genuine STACK BUFFER OVERFLOW** - the "level not unlocked"    *
*  dialog message alone (`"This Level Hasn't been unlocked yet!\n...\n\nPress  *
*  (A) to Play (B) to Cancel"` plus two up-to-3-digit level numbers) is 121    *
*  characters, and the title/author line (line ~49) can reach up to 50        *
*  (MAXTITLELEN) + 4 (" by ") + 75 (MAXAUTHORLEN) = 129 in the worst case -    *
*  both overflow a 100-word buffer, corrupting adjacent stack memory (this     *
*  dialect has no bounds checking - `strcpy`/`strcat`/`appendInt` all just     *
*  write straight past the end of an undersized destination). Confirmed as    *
*  the cause of a real user-reported "CPU halted" crash triggered by          *
*  selecting a locked level (which hits exactly the first, guaranteed-        *
*  overflowing message) - found by code review/measurement of the actual      *
*  format-string lengths against the declared buffer size, not by            *
*  reproducing the crash. Fixed by enlarging `Tekst` to 300, matching the      *
*  generous headroom every other message buffer in this game already uses     *
*  (`Game.c`'s `Msg` is 500, `GameFuncs.c`'s `printTitleInfo` buffer is 250).  *
***************************************************************************** */

void StageSelectInit()
{
    setCrankMoveThreshold(90);
    SelectMusic(musTitle);
    CWorldParts_LoadFromLevelPackFile(WorldParts, LevelPackFile, SelectedLevel, true);
}

void StageSelect()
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
    if(!AskingQuestion)
    {
        pd->graphics->drawBitmap(IMGBackground,0,0,kBitmapUnflipped);
        CWorldParts_Move(WorldParts);
        CWorldParts_Draw(WorldParts);
        pd->graphics->fillRect(0,ORIG_WINDOW_HEIGHT- 16*UI_HEIGHT_SCALE,320*UI_WIDTH_SCALE,17* UI_HEIGHT_SCALE,kColorWhite);
        pd->graphics->drawRect(0,ORIG_WINDOW_HEIGHT- 16*UI_HEIGHT_SCALE,320*UI_WIDTH_SCALE,17* UI_HEIGHT_SCALE,kColorBlack);
        if((strlen(LevelPackFile->LevelsMeta[SelectedLevel-1].title) > 0) || (strlen(LevelPackFile->LevelsMeta[SelectedLevel-1].author) > 0))
        {
            strcpy(Tekst, LevelPackFile->LevelsMeta[SelectedLevel-1].title);
            strcat(Tekst, " by ");
            if(strlen(LevelPackFile->LevelsMeta[SelectedLevel-1].author) > 0)
                strcat(Tekst, LevelPackFile->LevelsMeta[SelectedLevel-1].author);
            else
                strcat(Tekst, LevelPackFile->author);
            int w = pd->graphics->getTextWidth(font, Tekst, strlen(Tekst), kUTF8Encoding, 0);
            drawText(font,Tekst,strlen(Tekst),kUTF8Encoding,(ORIG_WINDOW_WIDTH - w) / 2,ORIG_WINDOW_HEIGHT- 13*UI_HEIGHT_SCALE);
        }

        pd->graphics->fillRect(0, 0, 320 * UI_WIDTH_SCALE, 16 * UI_HEIGHT_SCALE, kColorWhite);
        pd->graphics->drawRect(0, -1 * UI_HEIGHT_SCALE, 320 * UI_WIDTH_SCALE, 17 * UI_HEIGHT_SCALE, kColorBlack);

        strcpy(Tekst, "Level Pack: ");
        strcat(Tekst, LevelPackDisplayNames[SelectedLevelPack]);
        strcat(Tekst, " Level:");
        appendInt(Tekst, SelectedLevel);
        strcat(Tekst, "/");
        appendInt(Tekst, InstalledLevels);
        if(SelectedLevel <= UnlockedLevels)
            strcat(Tekst, " - A:Play");
        else
            strcat(Tekst, " - Locked!");
        drawText(font,Tekst,strlen(Tekst), kASCIIEncoding, 2*UI_WIDTH_SCALE,1*UI_HEIGHT_SCALE);

        if ((currButtons & kButtonB) && !(prevButtons & kButtonB))
        {
            GameState= GSTitleScreenInit;
            playMenuBackSound();
            CWorldParts_RemoveAll(WorldParts);
        }

        if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
        {
            playMenuSelectSound();
            if (SelectedLevel <= UnlockedLevels)
                GameState = GSGameInit;
            else
            {
                strcpy(Tekst,"This Level Hasn't been unlocked yet!\nDo you want to play the last unlocked\nlevel ");
                appendInt(Tekst, UnlockedLevels);
                strcat(Tekst, "/");
                appendInt(Tekst, InstalledLevels);
                strcat(Tekst, "\n\nPress (A) to Play (B) to Cancel");
                AskQuestion(IDLevelNotUnlocked, Tekst);
            }
        }

        if (CrankMove == CRANKMOVELEFT)
        {
            if (SelectedLevel != 1)
            {
                playMenuSound();
                SelectedLevel-=10;
                if (SelectedLevel < 1)
                    SelectedLevel = 1;
                CWorldParts_LoadFromLevelPackFile(WorldParts, LevelPackFile, SelectedLevel, true);
            }
        }

        if (CrankMove == CRANKMOVERIGHT)
        {
            if (SelectedLevel != InstalledLevels)
            {
                SelectedLevel+=10;
                playMenuSound();
                if (SelectedLevel > InstalledLevels)
                    SelectedLevel = InstalledLevels;
                CWorldParts_LoadFromLevelPackFile(WorldParts, LevelPackFile, SelectedLevel, true);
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
                    CWorldParts_LoadFromLevelPackFile(WorldParts, LevelPackFile, SelectedLevel, true);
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
                    CWorldParts_LoadFromLevelPackFile(WorldParts, LevelPackFile, SelectedLevel, true);
                }
            }
        }
    }
    else
    {
        if(AskQuestionUpdate(&id, &response, false))
        {
            if( id == IDLevelNotUnlocked)
            {
                if(response)
                {
                    SelectedLevel = UnlockedLevels;
                    CWorldParts_LoadFromLevelPackFile(WorldParts, LevelPackFile, SelectedLevel, true);
                    GameState = GSGameInit;
                }
            }
        }
    }
}
