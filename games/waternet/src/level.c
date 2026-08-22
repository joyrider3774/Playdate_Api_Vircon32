#include "string.h"

#include "level.h"
#include "commonvars.h"
#include "helperfuncs.h"

int generating = 0;

//generates a lookup table containing per "tile" value the possible x & y position
//based on the board size but only regenerate it if the board size had changed
// void generateLookupTable(int width, int height)
// {
//     if ((width == prevBoardWidth) && (height == prevBoardHeight))
//     {
//         return;
//     }

//     i = 0;
//     for (y=0; y != height; y++)
//     {
//         for (x=0; x != width; x++)
//         {
//             tmp = i+x;
//             lookUpTable[tmp].x = x;
//             lookUpTable[tmp].y = y;
//         }
//         i += width;
//     }
//     //remember current board size
//     prevBoardWidth = width;
//     prevBoardHeight = height;
// }

void drawLevel(void)
{
    //background
    for (int x = 0; x != maxBoardBgWidth; x++)
    {
        for (int y = 0; y != maxBoardBgHeight; y++)
        {
            set_bkg_tile_xy(x, y, emptyFloor);
        }
    }

    //Draw arrows for vertical / horizontal movement
    if (gameMode != gmRotate)
    {
        for (int x = 0; x != boardWidth; x++)
        {
            set_bkg_tile_xy(boardX + x, boardY - 1, arrowDown);
            set_bkg_tile_xy(boardX + x, boardY + boardHeight, arrowUp);
        }

        for (int y = 0; y != boardHeight; y++)
        {
            set_bkg_tile_xy(boardX - 1, boardY + y, arrowRight);
            set_bkg_tile_xy(boardX + boardWidth, boardY + y, arrowLeft);
        }
    }

    //level    

    int i16 = 0;
    for (int y = 0; y < boardHeight; y++)
    {
        for (int x = 0; x < boardWidth; x++)
        {
            set_bkg_tile_xy(boardX + x, boardY + y, level[i16 + x]);
        }
        i16 += boardWidth;
    }
}

void moveBlockDown(int aTile)
{
    int tmp = level[aTile + boardSize - boardWidth];
    for (int i= boardSize - boardWidth; i != 0 ; i -= boardWidth)
    {
        level[aTile + i] = level[aTile + i -boardWidth];
    }
    level[aTile] = tmp;
}

void moveBlockUp(int aTile)
{
    int tmp = level[aTile - boardSize + boardWidth];
    for (int i= boardSize - boardWidth; i != 0; i -= boardWidth)
    {
        level[aTile - i] = level[aTile - i + boardWidth];
    }
    level[aTile] = tmp;
}

// NOTE (Vircon32 port): this dialect's string.h has no memmove (only the
// strcpy/strcat family) and size_t doesn't exist - moveBlockRight/Left
// upstream used memmove() specifically because the shifted range always
// overlaps by one element; a naive forward-iterating copy would clobber a
// source cell before it's read. This is a direct, minimal in-place
// replacement: copies in whichever direction keeps that from happening.
void levelShift(int destStart, int srcStart, int count)
{
    if (destStart <= srcStart)
    {
        for (int i = 0; i < count; i++)
          level[destStart + i] = level[srcStart + i];
    }
    else
    {
        for (int i = count - 1; i >= 0; i--)
          level[destStart + i] = level[srcStart + i];
    }
}

void moveBlockRight(int aTile)
{
    int tmp = level[aTile + boardWidth - 1];
    levelShift(aTile + 1, aTile, boardWidth - 1);
    level[aTile] = tmp;
}

void moveBlockLeft(int aTile)
{
    int tmp = level[aTile - boardWidth + 1];
    levelShift(aTile - boardWidth + 1, aTile - boardWidth + 2, boardWidth - 1);
    level[aTile] = tmp;
}

//rotates a tile by change the tilenr in the level
//there are 16 tiles per set and there are 3 sets no water, water filled, and special start tiles
// NOTE (Vircon32 port): rewritten from a switch(level[aTile]) with 49 case
// labels (14 output groups x 3 tile-set repeats, +default) to an if/else-if
// chain - see mainLoop's own conversion in maingameloop.c for why: large
// switch statements reached through a stored callback were found to halt
// the CPU at runtime on this platform. rotateBlock isn't itself called
// through a callback, but it's reachable from mainLoop's call graph like
// everything else in the game, so it gets the same treatment as a
// precaution - this exact mapping (three raw tile-value "sets" all
// collapsing to the SAME output value, not a set-preserving rotation) is
// preserved exactly as upstream had it, not reinterpreted.
void rotateBlock(int aTile)
{
    int v = level[aTile];
    int base = v;
    if (base > 32) base -= 32;
    else if (base > 16) base -= 16;

    if (base == 1) level[aTile] = 2;
    else if (base == 2) level[aTile] = 4;
    else if (base == 3) level[aTile] = 6;
    else if (base == 4) level[aTile] = 8;
    else if (base == 5) level[aTile] = 10;
    else if (base == 6) level[aTile] = 12;
    else if (base == 7) level[aTile] = 14;
    else if (base == 8) level[aTile] = 1;
    else if (base == 9) level[aTile] = 3;
    else if (base == 10) level[aTile] = 5;
    else if (base == 11) level[aTile] = 7;
    else if (base == 12) level[aTile] = 9;
    else if (base == 13) level[aTile] = 11;
    else if (base == 14) level[aTile] = 13;
}

void shuffleSlide(int aTile)
{
    int rnd = rand() % 4;
    if (rnd == 0)
    {
        moveBlockUp((aTile % boardWidth) + boardSize - boardWidth);
    }
    else
    {
        if (rnd == 1)
        {
            moveBlockDown((aTile % boardWidth));
        }
        else
        {
            if(rnd == 2)
            {
                moveBlockLeft(boardWidth - 1 + aTile -(aTile % boardWidth));
            }
            else
            {
                moveBlockRight(aTile - (aTile % boardWidth));
            }
        }
    }
}

void shuffleRotate(int aTile)
{
    int rnd = rand() % 4;
    for (int i = 0; i < rnd; i++)
    {
        rotateBlock(aTile);
    }
}

void shuffleLevel(void)
{
    int rnd;
    int j = 0;
    while(j < boardSize)
    {
        if(gameMode == gmRotate)
        {
            shuffleRotate(j);
            j++;
        }
        else
        {
            if(gameMode == gmSlide)
            {
                shuffleSlide(j);
                //for speed up it should be fine as all slide levels are uneven in width / height (except random)
                j+=2;
            }
            else
            {
                if(gameMode == gmRotateSlide)
                {
                    rnd = rand() %2;
                    if(rnd == 0)
                    {
                        shuffleSlide(j);
                        //for speed up
                        j+=2;
                    }
                    else
                    {
                        shuffleRotate(j);
                        j++;
                    }
                }
            }
        }
    }
}

void handleConnectPoint(int aCurrentPoint, int* cellStack, int* cc)
{

    int lookUpX = aCurrentPoint % boardWidth;
    int lookUpY = aCurrentPoint / boardWidth;
    
    if ((lookUpY> 0) && (!(level[aCurrentPoint] & 1)))
    {
        int tmp = aCurrentPoint - boardWidth;
        int tmp2 = level[tmp];
        if (((tmp2 < 16) && (!(tmp2 & 4)) ) || 
        ((tmp2 > 15) && (!((tmp2 - 16) & 4))))
        {
            //adapt tile to filled tile
            if(level[aCurrentPoint] < 16)
            { 
                level[aCurrentPoint] += 16;
            }

            //add neighbour to cellstack of to handle tiles
            if (tmp2 < 16)
            {
                cellStack[(*cc)++] = tmp;
            }
        }
        
    }

    //if tile has passage to the east and east neigbour passage to the west 
    if  ((lookUpX  + 1 < boardWidth) && (!(level[aCurrentPoint] & 2)))
    {
        int tmp = aCurrentPoint + 1;
        int tmp2 = level[tmp];
        if (((tmp2 < 16) && (!(tmp2 & 8))) || 
        ((tmp2 > 15) && (!((tmp2 - 16) & 8))))
        {
            //adapt tile to filled tile
            if(level[aCurrentPoint] < 16)
            { 
                level[aCurrentPoint] += 16;
            }

            //add neighbour to cellstack of to handle tiles
            if (tmp2 < 16)
            {
                cellStack[(*cc)++] = tmp;
            }

        }
    }

    //if tile has passage to the south and south neigbour passage to the north 
    if ((lookUpY + 1 < boardHeight) && (!(level[aCurrentPoint] & 4 )))
    {
        int tmp = aCurrentPoint + boardWidth;
        int tmp2 = level[tmp];
        if (((tmp2 < 16) && (!(tmp2 & 1))) || 
        ((tmp2 > 15) && (!((tmp2 - 16) & 1))))
        {
            //adapt tile to filled tile
            if(level[aCurrentPoint] < 16)
            { 
                level[aCurrentPoint] += 16;
            }

            //add neighbour to cellstack of to handle tiles
            if (tmp2 < 16)
            {
                cellStack[(*cc)++] = tmp; 
            }
        } 
    }

    //if tile has passage to the west and west neigbour passage to the east 
    if  ((lookUpX > 0) && (!(level[aCurrentPoint] & 8)))
    {
        int tmp = aCurrentPoint - 1;
        int tmp2 = level[tmp];
        if (((tmp2 < 16) && (!(tmp2 & 2))) ||
        ((tmp2 > 15) && (!((tmp2 - 16) & 2))))
        {
            //adapt tile to filled tile
            if(level[aCurrentPoint] < 16)
            { 
                level[aCurrentPoint] += 16;
            }

            //add neighbour to cellstack of to handle tiles
            if(tmp2 < 16)
            {
                cellStack[(*cc)++] = tmp;
            }
        }  
    }

}

void updateConnected(void)
{
    int[maxBoardSize+1] cellStack;
    //reset all tiles to default not filled one
    for (int i= 0; i != boardSize; i++)
    {
        if (level[i] > 31)
        {
            level[i] -= 32;
        }
        else
        {
            if (level[i] > 15)
            {
                level[i] -= 16;
            }
        }
    } 

    //start with start tile
    int cc = 1;
    handleConnectPoint(startPos, cellStack, &cc);
    while(--cc > 0)
    {
        //if tile is bigger then 15 we already handled this one, continue with next one
        if ((level[cellStack[cc]] < 16))
        {
            handleConnectPoint(cellStack[cc], cellStack, &cc);
        }
    }

    //add start pos special tile
    if (level[startPos] > 15)
    {
        level[startPos] += 16;
    }
    else 
    {
        if (level[startPos] < 16)
        {
            level[startPos] += 32;
        }
    }

}

void generateLevel(void)
{
    int[4] neighbours = { 0,0,0,0 };
    int[maxBoardSize+5] cellStack;
    int currentPoint = 0;
    int visitedRooms = 1;
    int tmp, tmp2;
    int selectedNeighbour;
    int neighboursFound;
    int lookUpX, lookUpY;
    int rnd;
    int cc = 4;

    
    memset(cellStack, 0, maxBoardSize + 4);
    //generate a lookup table so we don't have to use modulus or divide constantly
    //generateLookupTable(boardWidth, boardHeight);
    
    //intial all walls value in every room we will remove bits of this value to remove walls
    memset(level, 0xf, boardSize);

    while (visitedRooms != boardSize)
    {
        neighboursFound = 0;
        lookUpX = currentPoint % boardWidth;
        lookUpY = currentPoint / boardWidth;

        tmp  = currentPoint+1; 
        //tile has neighbour to the right which we did not handle yet
        if (( lookUpX + 1 < boardWidth) && (level[tmp] == 0xf))
        {
            neighbours[neighboursFound++] = tmp;
        }
    
        tmp = currentPoint-1; 
        //tile has neighbour to the left which we did not handle yet
        if ((lookUpX > 0) && (level[tmp] == 0xf))
        {
            neighbours[neighboursFound++] = tmp;
        }

        tmp = currentPoint - boardWidth; 
        //tile has neighbour the north which we did not handle yet
        if ((lookUpY > 0) && (level[tmp] == 0xf))
        {
            neighbours[neighboursFound++] = tmp;
        }

        tmp = currentPoint + boardWidth; 
        //tile has neighbour the south which we did not handle yet
        if ((lookUpY + 1 < boardHeight) && (level[tmp] == 0xf))
        {
            neighbours[neighboursFound++] = tmp;
        }

        switch (neighboursFound)
        {
            case 0:
                currentPoint = cellStack[--cc];
                continue;
                break;
            default:
                rnd = rand() % neighboursFound;
                break;
        }
        selectedNeighbour = neighbours[rnd];      
        tmp = (selectedNeighbour % boardWidth);
        //tile has neighbour to the east
        if(tmp > lookUpX)
        {
            //remove west wall neighbour
            level[selectedNeighbour] &= ~(8);
            //remove east wall tile
            level[currentPoint] &= ~(2);
        }
        else // tile has neighbour to the west
        {
            if(tmp < lookUpX)
            {
                //remove east wall neighbour
                level[selectedNeighbour] &= ~(2);
                //remove west wall tile
                level[currentPoint] &= ~(8);
            }
            else // tile has neighbour to the north
            {
                tmp2 = selectedNeighbour / boardWidth;
                if(tmp2 < lookUpY)
                {
                    //remove south wall neighbour
                    level[selectedNeighbour] &= ~(4);
                    //remove north wall tile
                    level[currentPoint] &= ~(1);
                }
                else // tile has neighbour to the south
                {
                    if(tmp2 > lookUpY)
                    {
                        //remove north wall neighbour
                        level[selectedNeighbour] &= ~(1);
                        //remove south wall tile
                        level[currentPoint] &= ~(4);
                    }
                }
            }
        }
        
        //add tile to the cellstack
        if(neighboursFound > 1)
        {
            cellStack[cc++] = currentPoint;
        } 
        //set tile to the neighbour   
        currentPoint = selectedNeighbour;
        visitedRooms++;
    }
}

//when all board tiles are not below 16, the level is cleared
//as there are 16 tiles per tilegroup (no water, water, special start with water) 
int isLevelDone(void)
{
    for (int i=0; i != boardSize; i++)
    {
        if(level[i] < 16)
        {
            return 0;
        }
    }
    return 1;
}

void initLevel(int aRandomSeed)
{
    
    levelDone = 0;
    moves = 0;
    if(difficulty != diffRandom)
    { 
        //use level number + fixed value based on difficulty as seed for the random function
        //this makes sure every level from a difficulty will remain the same
        srand(selectedLevel + (difficulty * 500) + (gameMode * 50));
    }
    else
    {
        srand(aRandomSeed); 
    }
    //set boardsize and max level based on difficulty
    switch (difficulty)
    {
        case diffVeryEasy:
            boardWidth = 5;
            boardHeight = 5;
            maxLevel = levelCount;
            break;
        case diffEasy:
            boardWidth = 6;
            boardHeight = 6;
            maxLevel = levelCount;
            break;
        case diffNormal:
            boardWidth = 7;
            boardHeight = 7;
            maxLevel = levelCount;
            break;
        case diffHard:
            boardWidth = 8;
            boardHeight = 8;
            maxLevel = levelCount;
            break;
        case diffVeryHard:
            boardWidth = 10;
            boardHeight = 8;
            maxLevel = levelCount;
            break;    
        case diffRandom:
            boardWidth = 5 + (rand() % 6);
            boardHeight = 5 + (rand() % 4);
            maxLevel = 0; //special value with random
            break;
    }
    //add space for arrows based on same posadd value (1 or 0 depending if sliding is allowed)
    boardWidth -= posAdd + posAdd;
    boardHeight -= posAdd + posAdd;
    boardSize = boardWidth * boardHeight;
    //generate the level
    generateLevel();
    //startpoint of of level in center of screen
    boardX = (maxBoardBgWidth - boardWidth) >> 1;
    boardY = (maxBoardBgHeight  - boardHeight) >> 1;
    startPos = (boardWidth >> 1) + (boardHeight >> 1) * (boardWidth);
    //startpoint of tile with water and our cursor
    selectionX = boardWidth >> 1;
    selectionY = boardHeight >> 1;

    //level is currently the solution so we still need to shuffle it
    shuffleLevel();
    //update possibly connected tiles already starting from startpoint
    updateConnected();
}