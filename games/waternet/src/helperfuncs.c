#include "commonvars.h"
#include "helperfuncs.h"
#include "pd_api.h"
#include "savestate.h"


LCDBitmapTable* currentTiles;

void set_bkg_tile_xy(int ax, int ay, int tile)
{
    LCDBitmap* bitmap = pd->graphics->getTableBitmap(currentTiles, tile);
    if (bitmap)
    {
        pd->graphics->drawBitmap(bitmap, ax* tileSize, ay* tileSize, kBitmapUnflipped);
    }
}

void set_bkg_data(LCDBitmapTable* tiles)
{
    currentTiles = tiles;
}

void set_bkg_tiles(int ax, int ay, LCDBitmap* bitmap)
{
    pd->graphics->drawBitmap(bitmap, ax, ay, kBitmapUnflipped);
}

// NOTE (Vircon32 port): rewritten from a switch(skinSaveState()) with 23
// case labels to an if/else-if chain - see maingameloop.c's mainLoop for
// why (large switch statements reached through the update callback's call
// graph were found to halt the CPU at runtime on this platform).
void setBlockTilesAsBackground(void)
{
    int skin = skinSaveState();
    if (skin == 1) set_bkg_data(blockTiles2);
    else if (skin == 2) set_bkg_data(blockTiles3);
    else if (skin == 3) set_bkg_data(blockTiles4);
    else if (skin == 4) set_bkg_data(blockTiles5);
    else if (skin == 5) set_bkg_data(blockTiles6);
    else if (skin == 6) set_bkg_data(blockTiles7);
    else if (skin == 7) set_bkg_data(blockTiles8);
    else if (skin == 8) set_bkg_data(blockTiles9);
    else if (skin == 9) set_bkg_data(blockTiles10);
    else if (skin == 10) set_bkg_data(blockTiles11);
    else if (skin == 11) set_bkg_data(blockTiles12);
    else if (skin == 12) set_bkg_data(blockTiles13);
    else if (skin == 13) set_bkg_data(blockTiles14);
    else if (skin == 14) set_bkg_data(blockTiles15);
    else if (skin == 15) set_bkg_data(blockTiles16);
    else if (skin == 16) set_bkg_data(blockTiles17);
    else if (skin == 17) set_bkg_data(blockTiles18);
    else if (skin == 18) set_bkg_data(blockTiles19);
    else if (skin == 19) set_bkg_data(blockTiles20);
    else if (skin == 20) set_bkg_data(blockTiles21);
    else if (skin == 21) set_bkg_data(blockTiles22);
    else if (skin == 22) set_bkg_data(blockTiles23);
    else if (skin == 23) set_bkg_data(blockTiles24);
    else set_bkg_data(blockTiles);
}

void setInverted(int inverted)
{
    pd->display->setInverted(inverted);
    pd->system->setMenuItemValue(InvertedColorsOptionMenuItem, isInvertedSaveState());
}