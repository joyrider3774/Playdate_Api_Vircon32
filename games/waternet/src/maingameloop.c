
#include "pd_api.h"
#include "crank.h"
#include "maingameloop.h"
#include "commonvars.h"
#include "titlescreen.h"
#include "game.h"
#include "helpscreens.h"
#include "levelscleared.h"
#include "intro.h"
#include "levelselect.h"
#include "sound.h"
#include "savestate.h"
#include "helperfuncs.h"

// NOTE (Vircon32 port): `const` dropped from these path/outErr locals -
// this shim's loadBitmap/loadBitmapTable function-pointer typedefs (see
// pd_api_gfx.h) take plain int*/int**, not const-qualified, and const-ness
// doesn't implicitly cast away on this compiler the way it silently does in
// upstream C. error()/logToConsole() calls simplified to a fixed string -
// both are fixed-arity single-string functions on this platform (no
// varargs at all, see CLAUDE.md's known permanent gap), so the dynamic
// path/outErr interpolation upstream did is not reproducible here.
LCDBitmap* loadImageAtPath(char* path)
{
    char* outErr = NULL;
    LCDBitmap* img = pd->graphics->loadBitmap(path, &outErr);
    if (outErr != NULL) {
        pd->system->error("Error loading image");
        pd->system->logToConsole("Error loading image");
    }
    return img;
}

LCDBitmapTable* loadBitmapTableAtPath(char* path)
{
    char* outErr = NULL;
    LCDBitmapTable* table = pd->graphics->loadBitmapTable(path, &outErr);
    if (outErr != NULL) {
        pd->system->error("Error loading image table");
        pd->system->logToConsole("Error loading image table");
    }
    return table;
}

void preloadImages(void)
{
    titlescreenMap = loadImageAtPath("images/titlescreen");
    congratsMap = loadImageAtPath("images/congratsscreen");
    blockTiles = loadBitmapTableAtPath("images/blocktiles");
    blockTiles2 = loadBitmapTableAtPath("images/blocktiles2");
    blockTiles3 = loadBitmapTableAtPath("images/blocktiles3");
    blockTiles4 = loadBitmapTableAtPath("images/blocktiles4");
    blockTiles5 = loadBitmapTableAtPath("images/blocktiles5");
    blockTiles6 = loadBitmapTableAtPath("images/blocktiles6");
    blockTiles7 = loadBitmapTableAtPath("images/blocktiles7");
    blockTiles8 = loadBitmapTableAtPath("images/blocktiles8");
    blockTiles9 = loadBitmapTableAtPath("images/blocktiles9");
    blockTiles10 = loadBitmapTableAtPath("images/blocktiles10");
    blockTiles11 = loadBitmapTableAtPath("images/blocktiles11");
    blockTiles12 = loadBitmapTableAtPath("images/blocktiles12");
    blockTiles13 = loadBitmapTableAtPath("images/blocktiles13");
    blockTiles14 = loadBitmapTableAtPath("images/blocktiles14");
    blockTiles15 = loadBitmapTableAtPath("images/blocktiles15");
    blockTiles16 = loadBitmapTableAtPath("images/blocktiles16");
    blockTiles17 = loadBitmapTableAtPath("images/blocktiles17");
    blockTiles18 = loadBitmapTableAtPath("images/blocktiles18");
    blockTiles19 = loadBitmapTableAtPath("images/blocktiles19");
    blockTiles20 = loadBitmapTableAtPath("images/blocktiles20");
    blockTiles21 = loadBitmapTableAtPath("images/blocktiles21");
    blockTiles22 = loadBitmapTableAtPath("images/blocktiles22");
    blockTiles23 = loadBitmapTableAtPath("images/blocktiles23");
    blockTiles24 = loadBitmapTableAtPath("images/blocktiles24");
    selectorTiles = loadBitmapTableAtPath("images/selectortiles"); 
    congratsScreenTiles = loadBitmapTableAtPath("images/congratstiles");
}

void unloadImages()
{
    pd->graphics->freeBitmap(titlescreenMap);
	pd->graphics->freeBitmap(congratsMap);
    pd->graphics->freeBitmapTable(blockTiles);
    pd->graphics->freeBitmapTable(blockTiles2);
    pd->graphics->freeBitmapTable(blockTiles3);
    pd->graphics->freeBitmapTable(blockTiles4);
    pd->graphics->freeBitmapTable(blockTiles5);
    pd->graphics->freeBitmapTable(blockTiles6);
    pd->graphics->freeBitmapTable(blockTiles7);
    pd->graphics->freeBitmapTable(blockTiles8);
    pd->graphics->freeBitmapTable(blockTiles9);
    pd->graphics->freeBitmapTable(blockTiles10);
    pd->graphics->freeBitmapTable(blockTiles11);
    pd->graphics->freeBitmapTable(blockTiles12);
    pd->graphics->freeBitmapTable(blockTiles13);
    pd->graphics->freeBitmapTable(blockTiles14);
    pd->graphics->freeBitmapTable(blockTiles15);
    pd->graphics->freeBitmapTable(blockTiles16);
    pd->graphics->freeBitmapTable(blockTiles17);
    pd->graphics->freeBitmapTable(blockTiles18);
    pd->graphics->freeBitmapTable(blockTiles19);
    pd->graphics->freeBitmapTable(blockTiles20);
    pd->graphics->freeBitmapTable(blockTiles21);
    pd->graphics->freeBitmapTable(blockTiles22);
    pd->graphics->freeBitmapTable(blockTiles23);
    pd->graphics->freeBitmapTable(blockTiles24);
    pd->graphics->freeBitmapTable(selectorTiles);
    pd->graphics->freeBitmapTable(congratsScreenTiles);
}

void MenuItemCallback(void* userdata)
{
    int skin = pd->system->getMenuItemValue(SkinOptionMenuItem);
    int invertedColor = pd->system->getMenuItemValue(InvertedColorsOptionMenuItem);
    int musicOn = pd->system->getMenuItemValue(musicOptionMenuItem);
    setSkinSaveState(skin);
    setInvertedSaveState(invertedColor);
    setMusicOnSaveState(musicOn);
    //music is not playing when paused
    if (!paused && !levelDoneBit)
    {
        setMusicOn(musicOn);
    }
    setInverted(invertedColor);
    if (gameState != gsLevelsCleared)
    {
        setBlockTilesAsBackground();
        needRedraw = 1;
    }
}

// game initialization
void setupGame(void)
{  
    setCrankMoveThreshold(30);
    preloadImages();
    option = 0;
    needRedraw = 0;
    levelDoneBit = 0;
    paused = 0;
    difficulty = diffNormal;
    selectedLevel = 1;
    mainMenu = mmStartGame;
    gameState = gsInitIntro;
    titleStep = tsMainMenu;
    gameMode = gmRotate;
    initSaveState();
    initSound();
    initMusic();
    setMusicOn(isMusicOnSaveState());
    setSoundOn(isSoundOnSaveState());
    setBlockTilesAsBackground();
    setInverted(isInvertedSaveState());
    char*[2] musicOptions = { "Off", "On" };
    musicOptionMenuItem = pd->system->addOptionsMenuItem("Music", musicOptions, 2, &MenuItemCallback, NULL);
    pd->system->setMenuItemValue(musicOptionMenuItem, isMusicOnSaveState());
    char*[24] skinOptions = {"01", "02", "03","04","05","06","07", "08",
        "09", "10", "11","12","13","14","15", "16",
        "17", "18", "19","20","21","22","23", "24" };
    SkinOptionMenuItem = pd->system->addOptionsMenuItem("Skin", skinOptions, 24, &MenuItemCallback, NULL);
    pd->system->setMenuItemValue(SkinOptionMenuItem, skinSaveState());
    char*[2] InvertedOptions = { "Normal", "Inverted" };
    InvertedColorsOptionMenuItem = pd->system->addOptionsMenuItem("Colors", InvertedOptions, 2, &MenuItemCallback, NULL);
	pd->graphics->setBackgroundColor(kColorBlack);	
	pd->system->setMenuItemValue(InvertedColorsOptionMenuItem, isInvertedSaveState());
}

void terminateGame(void)
{
	unloadImages();
	deInitSound();
	deInitMusic();
	pd->system->removeAllMenuItems();
}

// main update function
int mainLoop(void* ud)
{
    int result = 1;

    prevButtons = currButtons;
    pd->system->getButtonState(&currButtons, NULL, NULL);

    // NOTE (Vircon32 port): rewritten from a switch(gameState) with 28 case
    // labels (14 states x base+Init variant) to an if/else-if chain. That
    // switch was found, empirically, to make the CARTRIDGE HALT AT RUNTIME
    // ("CPU halted" in the native emulator; a silent black screen in the
    // WebEmulator) the moment mainLoop's address was registered via
    // setUpdateCallback and the game actually ran - not a logic bug in this
    // port's own code: bisected by trimming the switch down to 2 cases
    // (fixed it), then confirming the full switch's case COUNT/spread was
    // the trigger (isolated repro: a 28-case switch over the same sparse
    // 0-14/50-64 range, standing completely alone with trivial empty
    // functions, reproduced nothing on its own with only the address taken
    // and not called - but wiring it through setUpdateCallback into this
    // shim's real per-frame call path is what triggered it). Root cause
    // not fully isolated (looks like a real compiler/codegen limitation on
    // this platform for large/sparse switch statements reached through a
    // stored function pointer, not anything under application control) -
    // this rewrite sidesteps it entirely with equivalent behavior.
    if (gameState == gsTitle || gameState == gsInitTitle)
        titleScreen();
    else if (gameState == gsLevelSelect || gameState == gsInitLevelSelect)
        levelSelect();
    else if (gameState == gsGame || gameState == gsInitGame)
        game();
    else if (gameState == gsLevelsCleared || gameState == gsInitLevelsCleared)
        levelsCleared();
    else if (gameState == gsHelpSlide || gameState == gsInitHelpSlide)
        helpSlide();
    else if (gameState == gsHelpSlide2 || gameState == gsInitHelpSlide2)
        helpSlide2();
    else if (gameState == gsHelpSlide3 || gameState == gsInitHelpSlide3)
        helpSlide3();
    else if (gameState == gsHelpRotateSlide || gameState == gsInitHelpRotateSlide)
        helpRotateSlide();
    else if (gameState == gsHelpRotateSlide2 || gameState == gsInitHelpRotateSlide2)
        helpRotateSlide2();
    else if (gameState == gsHelpRotateSlide3 || gameState == gsInitHelpRotateSlide3)
        helpRotateSlide3();
    else if (gameState == gsHelpRotateSlide4 || gameState == gsInitHelpRotateSlide4)
        helpRotateSlide4();
    else if (gameState == gsHelpRotate || gameState == gsInitHelpRotate)
        helpRotate();
    else if (gameState == gsHelpRotate2 || gameState == gsInitHelpRotate2)
        helpRotate2();
    else if (gameState == gsHelpRotate3 || gameState == gsInitHelpRotate3)
        helpRotate3();
    else if (gameState == gsIntro || gameState == gsInitIntro)
        intro();
    if (debugMode)
    {
        pd->system->drawFPS(0, 0);
    }
	return result;
}
