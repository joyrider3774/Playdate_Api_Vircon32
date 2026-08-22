/* *****************************************************************************
*  games/puzzleland/src/gamestates/gamecommon.c                               *
*  --------------------------------------------------------------------------- *
*  Port of the original gamecommon.c. Dialect changes from upstream:          *
*   - `pd->system->formatString(&ChrText, "Room Number: %d", Level)`/         *
*     `"Time: %02u:%02u:%02u"`/`"Room %d"` (variadic, doesn't exist) ->        *
*     manual itoa+strcat, matching every other port in this project. The      *
*     zero-padded `%02u` time fields use a small local helper,                *
*     `appendZeroPadded2`, since none of this dialect's stdlib functions do   *
*     zero-padding.                                                          *
*   - `LoadImages()`'s `formatString(&FileName, "graphics/border%d",teller+1)`*
*     -> itoa+strcat the same way.                                            *
*   - `int GetLevel(char *Password)` -> `int GetLevel(int* Password)`.        *
***************************************************************************** */

void appendZeroPadded2(int* dest, int value)
{
    int[16] num;
    if (value < 10)
        strcat(dest, "0");
    itoa(value, num, 10);
    strcat(dest, num);
}

void MenuItemCallback(void* userdata)
{
    // `userdata == &menuItem1` (comparing a `void*` against a typed pointer
    // global's address directly) needs an explicit `(void*)` cast on this
    // dialect - same fix as games/sokoban's/games/blips's own Menus.c.
    if (userdata == (void*)&menuItem1)
    {
        GameState = GSTitleScreenInit;
        stopTextSound();
    }

    if (userdata == (void*)&menuItem2)
    {
        NeedGameReset = true;
    }
}

void DestroyMenuItems(void)
{
    if (menuItem1)
    {
        pd->system->removeMenuItem(menuItem1);
        menuItem1 = NULL;
    }

    if (menuItem2)
    {
        pd->system->removeMenuItem(menuItem2);
        menuItem2 = NULL;
    }

    if (menuItem3)
    {
        pd->system->removeMenuItem(menuItem3);
        menuItem3 = NULL;
    }
}

void CreateGameMenuItems(void)
{
    DestroyMenuItems();
    //TitleScreen
    if (menuItem1 == NULL)
    {
        menuItem1 = pd->system->addMenuItem("Title Screen", &MenuItemCallback, &menuItem1);
    }

    if (menuItem2 == NULL)
    {
        menuItem2 = pd->system->addMenuItem("Reset Room", &MenuItemCallback, &menuItem2);
    }
}

void CreateOtherMenuItems(void)
{
    DestroyMenuItems();
    //TitleScreen
    if (menuItem1 == NULL)
    {
        menuItem1 = pd->system->addMenuItem("Title Screen", &MenuItemCallback, &menuItem1);
    }
}

int GetLevel(int* Password)
{
    int Result, Teller;
    Result = -1;
    for (Teller = 0; Teller < 36; Teller++)
    {
        if (strcmp(Password, LevelPasswords[Teller]) == 0)
        {
            Result = Teller;
            break;
        }
    }
    return Result;
}

void DrawPanel(void)
{
    // upstream requests kDrawModeInverted here specifically because the
    // HUD strip it draws onto (the top of roombackground.png/the black
    // clear() behind it, logical y 0..34) is BLACK - real Playdate draws
    // this text in WHITE against it. This shim's registered custom fonts
    // (Ash included) always draw their OWN baked ink color regardless of
    // draw mode (a documented limitation, first hit porting
    // games/playing-with-blocks and games/pdxlander - `setDrawMode` is
    // real bookkeeping only, see shim/pd_impl_bitmap.h's own header
    // comment) - Ash's ink is black, so requesting "inverted" text here
    // silently rendered black-on-black, genuinely invisible (confirmed via
    // a native-resolution WebEmulator capture, not just guessed). Fixed
    // the same way those two ports fixed the identical problem: a small
    // white background box (sized from the real text width/height) behind
    // the text, drawn in black - a highlighted label instead of literal
    // inverted text, but genuinely visible against the black HUD strip.
    int[64] ChrText;
    int[16] num;
    int textHeight = pd->graphics->getFontHeight(Ash);
    int textw;

    pd->graphics->pushContext(NULL);
    pd->graphics->setFont(Ash);

    strcpy(ChrText, "Room Number: ");
    itoa(Level, num, 10);
    strcat(ChrText, num);
    textw = pd->graphics->getTextWidth(Ash, ChrText, strlen(ChrText), kASCIIEncoding, 0);
    pd->graphics->fillRect(30, 4, textw, textHeight, kColorWhite);
    pd->graphics->drawText(ChrText, strlen(ChrText), kASCIIEncoding, 30, 4);

    strcpy(ChrText, "Time: ");
    appendZeroPadded2(ChrText, (EndTime - StartTime) / 3600);
    strcat(ChrText, ":");
    appendZeroPadded2(ChrText, ((EndTime - StartTime) % 3600) / 60);
    strcat(ChrText, ":");
    appendZeroPadded2(ChrText, (EndTime - StartTime) % 60);
    textw = pd->graphics->getTextWidth(Ash, ChrText, strlen(ChrText), kASCIIEncoding, 0);
    pd->graphics->fillRect(180, 4, textw, textHeight, kColorWhite);
    pd->graphics->drawText(ChrText, strlen(ChrText), kASCIIEncoding, 180, 4);

    pd->graphics->popContext();
}

void DrawPlayField(void)
{
    int Layers, X, Y;
    for (Layers = 0; Layers <= 1; Layers++)
        for (X = Cols - 1; X >= 0; X--)
            for (Y = Rows - 1; Y >= 0; Y--)
            {
                if (PlayField[Layers][X][Y] > 0)
                {
                    //simple line drawing of same type of blocks, this will form shapes which is way batter than what i had before
                    if (Layers == 1)
                        pd->graphics->drawBitmap(BlockActiveImage, XOffsetGame + X * BlockWidth, YOffsetGame + Y * BlockHeight, kBitmapUnflipped);
                    else
                        pd->graphics->drawBitmap(BlockImage, XOffsetGame + X * BlockWidth, YOffsetGame + Y * BlockHeight, kBitmapUnflipped);
                    if ((X == 0) || ((X > 0) && (PlayField[Layers][X - 1][Y] != PlayField[Layers][X][Y])))
                    {
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth, YOffsetGame + Y * BlockHeight, XOffsetGame + X * BlockWidth, YOffsetGame + Y * BlockHeight + BlockHeight, 1, kColorBlack);
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth + 1, YOffsetGame + Y * BlockHeight, XOffsetGame + X * BlockWidth + 1, YOffsetGame + Y * BlockHeight + BlockHeight, 1, kColorBlack);
                    }
                    if ((X == Cols - 1) || ((X < Cols - 1) && (PlayField[Layers][X + 1][Y] != PlayField[Layers][X][Y])))
                    {
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth + BlockWidth, YOffsetGame + Y * BlockHeight, XOffsetGame + X * BlockWidth + BlockWidth, YOffsetGame + Y * BlockHeight + BlockHeight, 1, kColorBlack);
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth + BlockWidth - 1, YOffsetGame + Y * BlockHeight, XOffsetGame + X * BlockWidth + BlockWidth - 1, YOffsetGame + Y * BlockHeight + BlockHeight, 1, kColorBlack);
                    }
                    if ((Y == 0) || ((Y > 0) && (PlayField[Layers][X][Y - 1] != PlayField[Layers][X][Y])))
                    {
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth, YOffsetGame + Y * BlockHeight, XOffsetGame + X * BlockWidth + BlockWidth, YOffsetGame + Y * BlockHeight, 1, kColorBlack);
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth, YOffsetGame + Y * BlockHeight + 1, XOffsetGame + X * BlockWidth + BlockWidth, YOffsetGame + Y * BlockHeight + 1, 1, kColorBlack);
                    }
                    if ((Y == Rows - 1) || ((Y < Rows - 1) && (PlayField[Layers][X][Y + 1] != PlayField[Layers][X][Y])))
                    {
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth, YOffsetGame + Y * BlockHeight + BlockHeight, XOffsetGame + X * BlockWidth + BlockWidth, YOffsetGame + Y * BlockHeight + BlockHeight, 1, kColorBlack);
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth, YOffsetGame + Y * BlockHeight + BlockHeight - 1, XOffsetGame + X * BlockWidth + BlockWidth, YOffsetGame + Y * BlockHeight + BlockHeight - 1, 1, kColorBlack);
                    }
                }

                if (PlayField[Layers][X][Y] < 0)
                {
                    pd->graphics->drawBitmap(BorderImages[abs(PlayField[Layers][X][Y]) - 1], XOffsetGame + X * BlockWidth, YOffsetGame + Y * BlockHeight, kBitmapUnflipped);
                    if ((X == Cols - 1) || ((X < Cols - 1) && (PlayField[Layers][X + 1][Y] != PlayField[Layers][X][Y])))
                    {
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth + BlockWidth, YOffsetGame + Y * BlockHeight, XOffsetGame + X * BlockWidth + BlockWidth, YOffsetGame + Y * BlockHeight + BlockHeight, 1, kColorBlack);
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth + BlockWidth + 1, YOffsetGame + Y * BlockHeight + 1, XOffsetGame + X * BlockWidth + BlockWidth + 1, YOffsetGame + Y * BlockHeight + BlockHeight, 1, kColorBlack);
                    }
                    if ((Y == Rows - 1) || ((Y < Rows - 1) && (PlayField[Layers][X][Y + 1] != PlayField[Layers][X][Y])))
                    {
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth, YOffsetGame + Y * BlockHeight + BlockHeight, XOffsetGame + X * BlockWidth + BlockWidth, YOffsetGame + Y * BlockHeight + BlockHeight, 1, kColorBlack);
                        pd->graphics->drawLine(XOffsetGame + X * BlockWidth + 1, YOffsetGame + Y * BlockHeight + BlockHeight + 1, XOffsetGame + X * BlockWidth + BlockWidth, YOffsetGame + Y * BlockHeight + BlockHeight + 1, 1, kColorBlack);
                    }
                }
            }
}

void LoadImages(void)
{
    int teller;
    int[16] num;
    int[64] FileName;
    BlockImage = loadImageAtPath("graphics/blockimage");
    BlockActiveImage = loadImageAtPath("graphics/blockactiveimage");
    for (teller = 0; teller < BorderCount; teller++)
    {
        strcpy(FileName, "graphics/border");
        itoa(teller + 1, num, 10);
        strcat(FileName, num);
        BorderImages[teller] = loadImageAtPath(FileName);
    }
    RoomBackground = loadImageAtPath("graphics/roombackground");
    StageClearKader = loadImageAtPath("graphics/stageclearkader");
    Bridge = loadImageAtPath("graphics/bridge");
    BridgeFrames = loadBitmapTableAtPath("graphics/bridge-frames");
}

void UnloadImages(void)
{
    int teller;
    for (teller = 0; teller < BorderCount; teller++)
    {
        pd->graphics->freeBitmap(BorderImages[teller]);
    }
    pd->graphics->freeBitmap(BlockImage);
    pd->graphics->freeBitmap(BlockActiveImage);
    pd->graphics->freeBitmap(RoomBackground);
    pd->graphics->freeBitmap(StageClearKader);
    pd->graphics->freeBitmap(Bridge);
    pd->graphics->freeBitmapTable(BridgeFrames);
}

void LoadSettings(void)
{
    SDFile* SettingsFile;
    SettingsFile = pd->file->open("settings.dat", kFileReadData);
    if (SettingsFile)
    {
        int tmp;
        pd->file->read(SettingsFile, &tmp, sizeof(int));
        setSoundOn(tmp);
        pd->file->read(SettingsFile, &tmp, sizeof(int));
        setMusicOn(tmp);
        pd->file->close(SettingsFile);
    }
    else
    {
        setSoundOn(true);
        setMusicOn(true);
    }
}

void SaveSettings(void)
{
    SDFile* SettingsFile;
    SettingsFile = pd->file->open("settings.dat", kFileWrite);
    if (SettingsFile)
    {
        int tmp = isSoundOn();
        pd->file->write(SettingsFile, &tmp, sizeof(int));
        tmp = isMusicOn();
        pd->file->write(SettingsFile, &tmp, sizeof(int));
        pd->file->close(SettingsFile);
    }
}
