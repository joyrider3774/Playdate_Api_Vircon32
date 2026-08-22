#include "commonvars.h"
#include "pd_api.h"


int startPos, menuPos, maxLevel, selectedLevel, boardX, boardY, difficulty,
    gameState, boardWidth, boardHeight, boardSize, levelDone, titleStep, gameMode, posAdd,
    mainMenu, option, debugMode, needRedraw, paused, levelDoneBit, fpsStep;

PDMenuItem* SkinOptionMenuItem;
PDMenuItem* InvertedColorsOptionMenuItem;
PDMenuItem* musicOptionMenuItem;

int selectionX, selectionY, i16;
int moves;
int randomSeedGame;
char[maxBoardSize] level;
PlaydateAPI* pd;
PDButtons currButtons, prevButtons;
LCDBitmap* titlescreenMap;
LCDBitmap* congratsMap;
LCDBitmapTable* blockTiles;
LCDBitmapTable* blockTiles2;
LCDBitmapTable* blockTiles3;
LCDBitmapTable* blockTiles4;
LCDBitmapTable* blockTiles5;
LCDBitmapTable* blockTiles6;
LCDBitmapTable* blockTiles7;
LCDBitmapTable* blockTiles8;
LCDBitmapTable* blockTiles9;
LCDBitmapTable* blockTiles10;
LCDBitmapTable* blockTiles11;
LCDBitmapTable* blockTiles12;
LCDBitmapTable* blockTiles13;
LCDBitmapTable* blockTiles14;
LCDBitmapTable* blockTiles15;
LCDBitmapTable* blockTiles16;
LCDBitmapTable* blockTiles17;
LCDBitmapTable* blockTiles18;
LCDBitmapTable* blockTiles19;
LCDBitmapTable* blockTiles20;
LCDBitmapTable* blockTiles21;
LCDBitmapTable* blockTiles22;
LCDBitmapTable* blockTiles23;
LCDBitmapTable* blockTiles24;
LCDBitmapTable* selectorTiles;
LCDBitmapTable* congratsScreenTiles;

void setPDPtr(PlaydateAPI* p) {
    pd = p;
}
