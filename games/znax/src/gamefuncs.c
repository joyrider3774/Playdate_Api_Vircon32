/* *****************************************************************************
*  games/znax/src/gamefuncs.c                                                 *
*  --------------------------------------------------------------------------- *
*  Port of the original gamefuncs.c. Dialect changes from upstream:           *
*   - `uint8_t calcCRC(void *data, size_t len)` -> `int`/`int` (no fixed-      *
*     width or `size_t` types here).                                         *
*   - `pd->system->formatString(...)` (doesn't exist on this platform at      *
*     all) -> Vircon32's real `itoa()` plus manual `strcpy`/`strcat` into a   *
*     fixed stack buffer, same pattern as every prior port. `DrawStatusBar`'s *
*     `"%02d"` (zero-padded 2-digit minutes/seconds) needed a small local     *
*     helper, `formatZeroPad2()`.                                            *
*   - `char chr(int ascii) { return (char)ascii; }`/`int ord(char chr) {      *
*     return (int)chr; }` -> both operate on plain `int` now (no separate     *
*     `char` type), making them effectively identity functions - kept for    *
*     structural fidelity since state_gethighscorename.c still calls them    *
*     the same way.                                                          *
***************************************************************************** */

#define SAVE_MAGIC 0xDADA

int calcCRC(void *data, int len) {
  int crc = 0;
  int *ptr = (int *)data;
  for (int i = 0; i < len; i++) {
    crc ^= ptr[i];
    for (int j = 0; j < 8; j++) {
      if (crc & 0x80)
        crc = (crc << 1) ^ 0x07;
      else
        crc <<= 1;
    }
  }
  return crc;
}

void SaveSettings()
{
    int sound = isSoundOn();
    int music = isMusicOn();
    SDFile* File = pd->file->open("settings", kFileWrite);
    if (File)
    {
        pd->file->write(File, &sound, sizeof(sound));
        pd->file->write(File, &music, sizeof(music));
        pd->file->close(File);
    }
}

void LoadSettings()
{
    int sound = 1;
    int music = 1;
    SDFile* File = pd->file->open("settings", kFileReadData);
    if (File)
    {
        pd->file->read(File, &sound, sizeof(sound));
        pd->file->read(File, &music, sizeof(music));
        pd->file->close(File);
    }
    setMusicOn(music);
    setSoundOn(sound);
}

void ResetHighScores()
{
    memset(&saveData, 0, sizeof(SaveData));
    saveData.magic = SAVE_MAGIC;

    for (int Teller = 0; Teller < 10; Teller++)
    {
        strcpy(saveData.HighScores[Fixed][Teller].PName, "joyrider");
        strcpy(saveData.HighScores[Relative][Teller].PName, "joyrider");
        saveData.HighScores[Fixed][Teller].PScore = 0;
        saveData.HighScores[Relative][Teller].PScore = 0;
    }
}

void LoadHighScores()
{
    SDFile* File = pd->file->open("savedata", kFileReadData);
    if (File)
    {
        pd->file->read(File, &saveData, sizeof(SaveData));
        pd->file->close(File);
    }
    //needs to be -int size because of crc not included in calculation
    int crc = calcCRC(&saveData, sizeof(SaveData) - sizeof(int));
    if (saveData.magic != SAVE_MAGIC || saveData.crc != crc)
    {
        ResetHighScores();
    }
}

void SaveHighScores()
{
    SDFile* File = pd->file->open("savedata", kFileWrite);
    if (File)
    {
        saveData.crc = calcCRC(&saveData, sizeof(SaveData) - sizeof(int));
        pd->file->write(File, &saveData, sizeof(SaveData));
        pd->file->close(File);
    }
}

// zero-padded 2-digit decimal (matches upstream's "%02d")
void formatZeroPad2( int value, int* dest )
{
    int[16] tmp;
    itoa(value, tmp, 10);
    if (strlen(tmp) < 2)
    {
        dest[0] = '0';
        strcpy(&dest[1], tmp);
    }
    else
        strcpy(dest, tmp);
}

// zero-padded 3-digit decimal (matches upstream's "%03d")
void formatZeroPad3( int value, int* dest )
{
    int[16] tmp;
    itoa(value, tmp, 10);
    int len = strlen(tmp);
    int pad = 3 - len;
    if (pad < 0)
        pad = 0;
    for (int i = 0; i < pad; i++)
        dest[i] = '0';
    strcpy(&dest[pad], tmp);
}

// space-padded, right-aligned 2-digit decimal (matches upstream's "%2d")
void formatSpacePad2( int value, int* dest )
{
    int[16] tmp;
    itoa(value, tmp, 10);
    if (strlen(tmp) < 2)
    {
        dest[0] = ' ';
        strcpy(&dest[1], tmp);
    }
    else
        strcpy(dest, tmp);
}

// zero-padded 7-digit decimal (matches upstream's "%07ld")
void formatZeroPad7( int value, int* dest )
{
    int[16] tmp;
    itoa(value, tmp, 10);
    int len = strlen(tmp);
    int pad = 7 - len;
    if (pad < 0)
        pad = 0;
    for (int i = 0; i < pad; i++)
        dest[i] = '0';
    strcpy(&dest[pad], tmp);
}

void DrawStatusBar()
{
    int[16] num1;
    int[16] num2;
    int[256] Text;

    if (AddToScore == 0)
    {
        strcpy(Text, "TIME:\n");
        formatZeroPad2(Timer / 60, num1);
        strcat(Text, num1);
        strcat(Text, ":");
        formatZeroPad2(Timer % 60, num2);
        strcat(Text, num2);
        strcat(Text, "\n     \n\nSCORE:\n");
        itoa(Score, num1, 10);
        strcat(Text, num1);
        strcat(Text, "\n\n\nLEFT:\n");
        itoa(movesLeft, num1, 10);
        strcat(Text, num1);
    }
    else
    {
        if (GameType == Relative)
        {
            strcpy(Text, "TIME:\n");
            formatZeroPad2(Timer / 60, num1);
            strcat(Text, num1);
            strcat(Text, ":");
            formatZeroPad2(Timer % 60, num2);
            strcat(Text, num2);
            strcat(Text, "\n+");
            formatZeroPad3(AddToScore / 400, num1);
            strcat(Text, num1);
            strcat(Text, "\n\nSCORE:\n");
            itoa(Score, num1, 10);
            strcat(Text, num1);
            strcat(Text, "\n+");
            itoa(AddToScore, num1, 10);
            strcat(Text, num1);
            strcat(Text, "\n\nLEFT:\n");
            itoa(movesLeft, num1, 10);
            strcat(Text, num1);
        }
        else
        {
            strcpy(Text, "TIME:\n");
            formatZeroPad2(Timer / 60, num1);
            strcat(Text, num1);
            strcat(Text, ":");
            formatZeroPad2(Timer % 60, num2);
            strcat(Text, num2);
            strcat(Text, "\n     \n\nSCORE:\n");
            itoa(Score, num1, 10);
            strcat(Text, num1);
            strcat(Text, "\n+");
            itoa(AddToScore, num1, 10);
            strcat(Text, num1);
            strcat(Text, "\n\nLEFT:\n");
            itoa(movesLeft, num1, 10);
            strcat(Text, num1);
        }
    }

    drawTextColor(true, NULL, font, Text, strlen(Text), kASCIIEncoding, 247, 10, kColorBlack, false);
}

int chr(int ascii)
{
    return ascii;
}

int ord(int ch)
{
    return ch;
}

void loadGraphics()
{
    int* err;
    IMG_timeover = pd->graphics->loadBitmap("images/timeover", &err);
    IMG_highscores = pd->graphics->loadBitmap("images/highscores", &err);
    IMG_background = pd->graphics->loadBitmap("images/background", &err);
    IMG_ready = pd->graphics->loadBitmap("images/ready", &err);
    IMG_go = pd->graphics->loadBitmap("images/go", &err);
    IMG_intro1 = pd->graphics->loadBitmap("images/intro1", &err);
    IMG_intro2 = pd->graphics->loadBitmap("images/intro2", &err);
    IMG_titlescreen = pd->graphics->loadBitmap("images/titlescreen", &err);
    IMG_credits = pd->graphics->loadBitmap("images/credits", &err);
    IMG_cursor = pd->graphics->loadBitmap("images/cursor", &err);
    IMG_play1 = pd->graphics->loadBitmap("images/play1", &err);
    IMG_play2 = pd->graphics->loadBitmap("images/play2", &err);
    IMG_highscores1 = pd->graphics->loadBitmap("images/highscores1", &err);
    IMG_highscores2 = pd->graphics->loadBitmap("images/highscores2", &err);
    IMG_credits1 = pd->graphics->loadBitmap("images/credits1", &err);
    IMG_credits2 = pd->graphics->loadBitmap("images/credits2", &err);
    IMG_selectgametype = pd->graphics->loadBitmap("images/selectgame", &err);
    IMG_fixedtimer1 = pd->graphics->loadBitmap("images/fixedtimer1", &err);
    IMG_fixedtimer2 = pd->graphics->loadBitmap("images/fixedtimer2", &err);
    IMG_relativetimer1 = pd->graphics->loadBitmap("images/relativetimer1", &err);
    IMG_relativetimer2 = pd->graphics->loadBitmap("images/relativetimer2", &err);

    IMG_blocks = pd->graphics->loadBitmapTable("images/blocks", &err);
}

void unloadGraphics()
{
    if (IMG_timeover)
        pd->graphics->freeBitmap(IMG_timeover);
    if (IMG_highscores)
        pd->graphics->freeBitmap(IMG_highscores);
    if (IMG_background)
        pd->graphics->freeBitmap(IMG_background);
    if (IMG_ready)
        pd->graphics->freeBitmap(IMG_ready);
    if (IMG_go)
        pd->graphics->freeBitmap(IMG_go);
    if (IMG_intro1)
        pd->graphics->freeBitmap(IMG_intro1);
    if (IMG_intro2)
        pd->graphics->freeBitmap(IMG_intro2);
    if (IMG_titlescreen)
        pd->graphics->freeBitmap(IMG_titlescreen);
    if (IMG_credits)
        pd->graphics->freeBitmap(IMG_credits);
    if (IMG_cursor)
        pd->graphics->freeBitmap(IMG_cursor);
    if (IMG_play1)
        pd->graphics->freeBitmap(IMG_play1);
    if (IMG_play2)
        pd->graphics->freeBitmap(IMG_play2);
    if (IMG_highscores1)
        pd->graphics->freeBitmap(IMG_highscores1);
    if (IMG_highscores2)
        pd->graphics->freeBitmap(IMG_highscores2);
    if (IMG_credits1)
        pd->graphics->freeBitmap(IMG_credits1);
    if (IMG_credits2)
        pd->graphics->freeBitmap(IMG_credits2);
    if (IMG_selectgametype)
        pd->graphics->freeBitmap(IMG_selectgametype);
    if (IMG_fixedtimer1)
        pd->graphics->freeBitmap(IMG_fixedtimer1);
    if (IMG_fixedtimer2)
        pd->graphics->freeBitmap(IMG_fixedtimer2);
    if (IMG_relativetimer1)
        pd->graphics->freeBitmap(IMG_relativetimer1);
    if (IMG_relativetimer2)
        pd->graphics->freeBitmap(IMG_relativetimer2);

    if (IMG_blocks)
        pd->graphics->freeBitmapTable(IMG_blocks);
}
