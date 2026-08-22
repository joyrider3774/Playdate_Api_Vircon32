/* *****************************************************************************
*  games/sokoban/src/GameFuncs.c                                              *
*  --------------------------------------------------------------------------- *
*  Port of the original GameFuncs.c, trimmed to match the slimmed-down         *
*  GameFuncs.h (see that file's own header comment for the full reasoning).    *
*                                                                              *
*   - `pd->system->formatString(...)` (doesn't exist on this platform at all)  *
*     -> manual `strcpy`/`strcat` plus the new `appendInt()` helper (Vircon32's *
*     real `itoa()` under the hood) everywhere a real `%d` substitution is     *
*     needed. Every format string this game still uses (after the level-      *
*     editor/dynamic-pack cuts) only ever needs plain `%d`/`%s` with no width  *
*     or padding specifiers, so one small helper covers every remaining call   *
*     site - no zero-pad/space-pad helpers needed here, unlike games/znax.    *
*   - `FindLevels()` originally scanned the filesystem for numbered level-     *
*     override files past the pack's own built-in level count (an editor-only  *
*     concept - a game with the ability to ADD levels beyond what shipped in    *
*     the pack file). With no editor and no filesystem-backed overrides at      *
*     all, `InstalledLevels` is simply the baked pack's own `LevelCount`.      *
*   - `LoadUnlockData`/`SaveUnlockData` used `"%s.dat"` (one save file PER      *
*     installed pack, by name). With 19 baked-in packs but only                *
*     `PD_FILE_MAX_NAMED_FILES` (8) named-file slots on this shim's memory     *
*     card, one file per pack doesn't fit - all 19 packs' unlock progress now  *
*     shares ONE fixed file (`"unlockdata.dat"`), holding `SelectedLevelPack`  *
*     plus the whole `UnlockedLevelsPerPack[NUMLEVELPACKS]` array as one       *
*     fixed-size block (see Common.h's own header comment).                   *
*   - `printTitleInfo()` simplified: the original branched on whether the      *
*     current pack was a real `LevelPackFile` (show its `author` field) or a   *
*     legacy on-disk single-level-per-file pack (show a separately-loaded      *
*     `credits.dat`'s contents) - only the first case is reachable now (every  *
*     baked-in pack is always `LevelPackFile`-backed and always Loaded).       *
***************************************************************************** */

void appendInt(int* dest, int value)
{
    int[16] tmp;
    itoa(value, tmp, 10);
    strcat(dest, tmp);
}

void FindLevels()
{
    InstalledLevels = LevelPackFile->LevelCount;
}

void LoadGraphics()
{
    if(IMGBackground)
        pd->graphics->freeBitmap(IMGBackground);
    if(IMGFloor)
        pd->graphics->freeBitmap(IMGFloor);
    if(IMGSpot)
        pd->graphics->freeBitmap(IMGSpot);
    if(IMGEmpty)
        pd->graphics->freeBitmap(IMGEmpty);
    if(IMGWall)
        pd->graphics->freeBitmap(IMGWall);
    if(IMGTitleScreen)
        pd->graphics->freeBitmap(IMGTitleScreen);
    if(IMGPlayerTable)
        pd->graphics->freeBitmapTable(IMGPlayerTable);
    if(IMGBoxTable)
        pd->graphics->freeBitmapTable(IMGBoxTable);

    IMGFloor = loadImageAtPath("graphics/floor");
    IMGWall = loadImageAtPath("graphics/wall");
    IMGSpot = loadImageAtPath("graphics/spot");
    IMGEmpty = loadImageAtPath("graphics/empty");
    IMGBackground = loadImageAtPath("graphics/background");
    IMGTitleScreen = loadImageAtPath("graphics/titlescreen");
    IMGPlayerTable = loadBitmapTableAtPath("graphics/player");
    IMGBoxTable = loadBitmapTableAtPath("graphics/box");
}

void UnLoadGraphics()
{
    if(IMGBackground)
        pd->graphics->freeBitmap(IMGBackground);
    if(IMGFloor)
        pd->graphics->freeBitmap(IMGFloor);
    if(IMGSpot)
        pd->graphics->freeBitmap(IMGSpot);
    if(IMGEmpty)
        pd->graphics->freeBitmap(IMGEmpty);
    if(IMGWall)
        pd->graphics->freeBitmap(IMGWall);
    if(IMGTitleScreen)
        pd->graphics->freeBitmap(IMGTitleScreen);
    if(IMGPlayerTable)
        pd->graphics->freeBitmapTable(IMGPlayerTable);
    if(IMGBoxTable)
        pd->graphics->freeBitmapTable(IMGBoxTable);

    IMGBackground = NULL;
    IMGSpot = NULL;
    IMGEmpty = NULL;
    IMGWall = NULL;
    IMGTitleScreen = NULL;
    IMGFloor = NULL;
    IMGPlayerTable = NULL;
    IMGBoxTable = NULL;
}

void printTitleInfo()
{
    int[250] Tekst;
    int w;
    if(strlen(LevelPackFile->author) > 0)
    {
        strcpy(Tekst, "Levels by ");
        strcat(Tekst, LevelPackFile->author);
        w = pd->graphics->getTextWidth(RobotoMedium, Tekst, strlen(Tekst), kUTF8Encoding, 0);
        drawText(RobotoMedium, Tekst, strlen(Tekst), kUTF8Encoding, (ORIG_WINDOW_WIDTH - w) / 2, 200);
    }
}

int chr(int ascii)
{
    return ascii;
}

int ord(int ch)
{
    return ch;
}

bool AskQuestionUpdate(int* Id, bool* Answer, bool MustBeAButton)
{
    *Answer = false;
    *Id = AskingQuestionID;

    if (AskingQuestionID > -1)
    {
        if ((currButtons & kButtonA) && !(prevButtons & kButtonA))
        {
            *Answer = true;
            AskingQuestion = false;
            AskingQuestionID = -1;
            prevButtons = currButtons;
            playMenuSelectSound();
            return true;
        }

        if ((currButtons & kButtonB) && !(prevButtons & kButtonB))
        {
            *Answer = false;
            AskingQuestion = false;
            AskingQuestionID = -1;
            prevButtons = currButtons;
            playMenuBackSound();
            return true;
        }
    }
    return false;
}

void AskQuestion(int Id, int* Msg)
{
    int fh = pd->graphics->getFontHeight(font);
    int count = 0;
    int* s = Msg;
    while (*s) {
        if (*s == '\n')
            count++;
        s++;
    }
    int diffy = 0;
    //add some lowering as title box is not centered
    if (GameState == GSTitleScreen)
        diffy = 12;
    int MsgHeight = (count+1) * fh;
    int MsgWidth = pd->graphics->getTextWidth(font, Msg, strlen(Msg), kUTF8Encoding, 0);
    int MsgX = (ORIG_WINDOW_WIDTH - MsgWidth) >> 1;
    int MsgY = (ORIG_WINDOW_HEIGHT - MsgHeight) >> 1;
    pd->graphics->fillRect(MsgX -5 ,MsgY - 5 + diffy,MsgWidth + 10, MsgHeight + 10,kColorWhite);
    pd->graphics->drawRect(MsgX - 5, MsgY - 5 + diffy, MsgWidth + 10, MsgHeight + 10, kColorBlack);
    pd->graphics->drawRect(MsgX - 3, MsgY - 3 + diffy, MsgWidth + 6, MsgHeight + 6, kColorBlack);
    drawText(font, Msg, strlen(Msg), kUTF8Encoding, MsgX, MsgY + diffy);

    AskingQuestionID = Id;
    AskingQuestion = true;
    prevButtons = currButtons;
}

void SaveUnlockData()
{
    UnlockedLevelsPerPack[SelectedLevelPack] = UnlockedLevels;
    SDFile *Fp;
    Fp = pd->file->open("unlockdata.dat",kFileWrite);
    if (Fp)
    {
        pd->file->write(Fp, &SelectedLevelPack, sizeof(SelectedLevelPack));
        pd->file->write(Fp, UnlockedLevelsPerPack, sizeof(int)*NUMLEVELPACKS);
        pd->file->close(Fp);
    }
}

void LoadUnlockDataFromDisk()
{
    for (int i = 0; i < NUMLEVELPACKS; i++)
        UnlockedLevelsPerPack[i] = 1;
    SelectedLevelPack = 0;
    SDFile *Fp = pd->file->open("unlockdata.dat", kFileReadData);
    if (Fp)
    {
        int savedPack = 0;
        pd->file->read(Fp, &savedPack, sizeof(savedPack));
        pd->file->read(Fp, UnlockedLevelsPerPack, sizeof(int)*NUMLEVELPACKS);
        pd->file->close(Fp);
        if ((savedPack >= 0) && (savedPack < NUMLEVELPACKS))
            SelectedLevelPack = savedPack;
    }
}

void SelectLevelPack(int index)
{
    SelectedLevelPack = index;
    CLevelPackFile_parseText(LevelPackFile, LevelPackTexts[SelectedLevelPack], NrOfCols, NrOfRows, false);
    LevelPackFile->Loaded = true;
    FindLevels();
    UnlockedLevels = UnlockedLevelsPerPack[SelectedLevelPack];
    if ((UnlockedLevels > InstalledLevels) || (UnlockedLevels < 1))
        UnlockedLevels = 1;
}
