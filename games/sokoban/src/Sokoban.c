/* *****************************************************************************
*  games/sokoban/src/Sokoban.c                                                *
*  --------------------------------------------------------------------------- *
*  Port of the original Sokoban.c. `setupGame()` dropped `pd->file->           *
*  mkdir("levelpacks")`/`SearchForLevelPacks()`/`LoadSettings()` (scanned a    *
*  filesystem directory for arbitrary user-installed packs, see Common.h's     *
*  own header comment) and instead calls `setupLevelPackTables()`              *
*  (leveldata.h, wires up the 19 build-time-baked packs' arrays),              *
*  `LoadUnlockDataFromDisk()` (restores saved unlock progress + last-selected  *
*  pack index, GameFuncs.c) and `SelectLevelPack()` (parses that pack's real   *
*  text via `CLevelPackFile_parseText()` - a full parse, `MetaOnly = false`,   *
*  since gameplay needs the real level layouts). `terminateGame()` dropped     *
*  `SaveSettings()` (folded into `SaveUnlockData()` now - see GameFuncs.c).    *
***************************************************************************** */

void setupGame()
{
    //Reset Globals first

    GameState = GSTitleScreenInit;
    Selection = 0;
    InstalledLevels = 0;
    SelectedLevel = 0;
    UnlockedLevels = 1;
    showFPS = false;
    paused = false;
    framecount = 0;
    //normal game stuff

    registerSokobanAssets();
    setupLevelPackTables();

    srand(pd->system->getCurrentTimeMilliseconds());
    font = loadFontAtPath("fonts/Roboto-Black-12");
    BigFont = loadFontAtPath("fonts/Roboto-Black-16");
    RobotoMedium = loadFontAtPath("fonts/Roboto-Black-24");
    WorldParts = CWorldParts_Create();

    LevelPackFile = CLevelPackFile_Create();
    LoadUnlockDataFromDisk();
    SelectLevelPack(SelectedLevelPack);

    initSound();
    initMusic();
    LoadGraphics();
    setMusicOn(true);
    setSoundOn(true);
}

void terminateGame()
{
    CWorldParts_RemoveAll(WorldParts);
    CWorldParts_Destroy(WorldParts);
    CLevelPackFile_Destroy(LevelPackFile);
    UnLoadGraphics();
    deInitSound();
    deInitMusic();
    font = NULL;
    BigFont = NULL;
    RobotoMedium = NULL;
    DestroyMenuItems();
}


int mainLoop(void* ud)
{
    if (paused)
        return 1;
    prevButtons = currButtons;
    pd->system->getButtonState(&currButtons, NULL, NULL);

    switch(GameState)
    {
        case GSTitleScreenInit:
        case GSTitleScreen :
            TitleScreen();
            break;
        case GSCreditsInit:
        case GSCredits :
            Credits();
            break;
        case GSGameInit:
        case GSGame :
            Game();
            break;
        case GSStageSelectInit:
        case GSStageSelect:
            StageSelect();
            break;
    }
    if (showFPS)
        pd->system->drawFPS(0, 0);
    framecount++;
    return 1;
}
