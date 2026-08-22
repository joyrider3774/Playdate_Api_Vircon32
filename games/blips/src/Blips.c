/* *****************************************************************************
*  games/blips/src/Blips.c                                                    *
*  --------------------------------------------------------------------------- *
*  Port of the original Blips.c. `setupGame()` dropped `pd->file->              *
*  mkdir("levelpacks")`/`SearchForLevelPacks()` (scanned a filesystem            *
*  directory for arbitrary user-installed packs, see Common.h's own header      *
*  comment) and instead calls `registerBlipsAssets()`/`setupLevels()`           *
*  (vircon_assets.c/Levels.h, wire up the build-time-baked textures/sounds/     *
*  level packs), `LoadUnlockDataFromDisk()` + `LoadSettings()` (restores        *
*  saved unlock progress, last-selected pack, and music/sound toggles).         *
*  `terminateGame()` dropped `UnLoadGraphics`'s original inline body in favor   *
*  of the already-factored `UnLoadGraphics()` (GameFuncs.c). `LevelEditor`/     *
*  `LevelEditorMenu`/`Options`... wait - `Options`/`Instructions` ARE kept       *
*  (real, non-editor screens); only the level-editor's own two `GSLevelEditor*` *
*  states are gone from the dispatch switch.                                   *
***************************************************************************** */

void setupGame( void )
{
    GameState = GSIntroInit;
    Selection = 0;
    InstalledLevels = 0;
    SelectedLevel = 0;
    SelectedLevelPack = 0;
    UnlockedLevels = 1;
    AskingQuestionID = -1;
    showFPS = false;
    paused = false;
    framecount = 0;
    frameUpStart = 0;
    frameDownStart = 0;
    frameLeftStart = 0;
    frameRightStart = 0;
    frameAStart = 0;

    registerBlipsAssets();
    setupLevels();

    srand( pd->system->getCurrentTimeMilliseconds() );
    font = loadFontAtPath( "fonts/Roboto-Black-12" );
    BigFont = loadFontAtPath( "fonts/Roboto-Black-16" );
    RobotoMedium = loadFontAtPath( "fonts/Roboto-Black-24" );
    WorldParts = CWorldParts_Create();

    LoadUnlockDataFromDisk();
    LoadSettings();

    initSound();
    initMusic();
    LoadGraphics();
}

void terminateGame( void )
{
    SaveSettings();
    UnLoadGraphics();
    deInitSound();
    deInitMusic();
    font = NULL;
    BigFont = NULL;
    RobotoMedium = NULL;
    CWorldParts_RemoveAll( WorldParts );
    CWorldParts_Destroy( WorldParts );
    DestroyMenuItems();
}


int mainLoop( void* ud )
{
    if (paused)
        return 1;
    prevButtons = currButtons;
    pd->system->getButtonState( &currButtons, NULL, NULL );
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
        case GSCreditsInit:
        case GSCredits:
            Credits();
            break;
        case GSGameInit:
        case GSGame:
            Game();
            break;
        case GSStageSelectInit:
        case GSStageSelect:
            StageSelect();
            break;
        case GSOptionsInit:
        case GSOptions:
            Options();
            break;
        case GSInstructionsInit:
        case GSInstructions:
            Instructions();
            break;
    }

    if (showFPS)
        pd->system->drawFPS( 0, 0 );
    framecount++;
    return 1;
}
