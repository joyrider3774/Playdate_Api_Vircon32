/* *****************************************************************************
*  games/puzzleland/src/puzzleland.c                                          *
*  --------------------------------------------------------------------------- *
*  Port of the original puzzleland.c. Dialect changes from upstream:          *
*   - `mainLoop`'s FPS overlay used `pd->system->formatString(&Text, "%f      *
*     %f", CurrentMs, 1000.0f/CurrentMs)` (variadic + a malloc'd string,       *
*     neither of which exist here) -> a fixed local `int[32]` buffer built    *
*     with itoa (integer ms/fps only, no decimal - a debug overlay, not a     *
*     gameplay-visible feature; `showFps` defaults `false` and is only ever   *
*     turned on by holding Up during the intro screen, matching upstream's    *
*     own easter-egg-only reach).                                            *
*   - `switch(GameState){ case GSIntroInit: case GSIntro: ... }` in           *
*     `mainLoop` was kept as a real switch - only 11 cases, well under the    *
*     ~25-case CPU-halt trap documented in CLAUDE.md's waternet section.     *
***************************************************************************** */

void LoadFonts(void)
{
    Nano = loadFontAtPath("fonts/Nano Sans/Nano Sans");
    Mini = loadFontAtPath("fonts/Mini Sans/Mini Sans");
    Mini2X = loadFontAtPath("fonts/Mini Sans 2X/Mini Sans 2X");
    Ash = loadFontAtPath("fonts/Asheville-Sans-14-Bold/Asheville-Sans-14-Bold");
}

void terminateGame(void)
{
    switch (GameState)
    {
        case GSIntro:
            IntroDeInit();
            break;
        case GSTitleScreen:
            TitleScreenDeInit();
            break;
        case GSOldManSpeaking:
            OldManSpeakingDeInit();
            break;
        case GSPasswordEntry:
            PassWordEntryDeInit();
            break;
        case GSCredits:
            CreditsDeInit();
            break;
        case GSOptions:
            OptionsDeInit();
            break;
        case GSGame:
            GameDeInit();
            break;
        case GSStageClear:
            StageClearDeInit();
            break;
        case GSNextStage:
            if (Level == 0)
                NextStageLevel0DeInit();
            else
                NextStageLevel1to35DeInit();
            break;
        case GSStageSelect:
            StageSelectDeInit();
            break;
        default:
            break;
    }
    DestroyMenuItems();
    deInitSound();
    deInitMusic();
    UnloadImages();
    SaveSettings();
    CHand_Destroy(Hand);
}

void resetGlobals(void)
{
    prevLogTime = 0;
    GameState = GSIntroInit;
    NeedGameReset = false;
    OldTime = 0;
}

void setupGame(void)
{
    resetGlobals();
    initSound();
    initMusic();
    LoadFonts();
    LoadImages();
    LoadSettings();
    pd->graphics->setFont(Mini);
    Hand = CHand_Create();
}

int mainLoop(void* ud)
{
    prevButtons = currButtons;
    pd->system->getButtonState(&currButtons, NULL, NULL);
    switch (GameState)
    {
        case GSIntroInit:
        case GSIntro:
            Intro();
            break;
        case GSTitleScreenInit:
        case GSTitleScreen:
            TitleScreen();
            break;
        case GSOldManSpeakingInit:
        case GSOldManSpeaking:
            OldManSpeaking();
            break;
        case GSPasswordEntryInit:
        case GSPasswordEntry:
            PasswordEntry();
            break;
        case GSCreditsInit:
        case GSCredits:
            Credits();
            break;
        case GSOptionsInit:
        case GSOptions:
            Options();
            break;
        case GSGameInit:
        case GSGame:
            Game();
            break;
        case GSStageClearInit:
        case GSStageClear:
            StageClear();
            break;
        case GSNextStageInit:
        case GSNextStage:
            if (Level == 0)
                NextStageLevel0();
            else
                NextStageLevel1to35();
            break;
        case GSStageSelectInit:
        case GSStageSelect:
            StageSelect();
            break;
        default:
            break;
    }
    if (showFps)
    {
        Frames++;
        if (pd->system->getCurrentTimeMilliseconds() - FrameTime >= 1000)
        {
            CurrentMs = 1000.0 / Frames;
            Frames = 0;
            FrameTime += 1000;
        }
        int[32] num;
        int[32] Text;
        strcpy(Text, "ms:");
        itoa((int)CurrentMs, num, 10);
        strcat(Text, num);
        strcat(Text, " fps:");
        if (CurrentMs > 0.0)
            itoa((int)(1000.0 / CurrentMs), num, 10);
        else
            itoa(0, num, 10);
        strcat(Text, num);
        pd->graphics->pushContext(NULL);
        pd->graphics->setFont(Mini2X);
        pd->graphics->fillRect(0, 0, pd->graphics->getTextWidth(Mini2X, Text, strlen(Text), kASCIIEncoding, 0), 16, kColorWhite);
        pd->graphics->drawText(Text, strlen(Text), kASCIIEncoding, 0, 0);
        pd->graphics->popContext();
    }
    if (BatteryMonitoring)
    {
        pd->system->setAutoLockDisabled(true);
        prevLogTime = logPower("power.csv", 60, prevLogTime);
    }
    return 1;
}
